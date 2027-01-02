include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The shader compiler, DXC, from its sources (dxc-source), with DXC's own settings (cmake/caches/PredefinedParams.cmake:
# SPIR-V on, no LLVM targets), the dxcompiler library alone: no build of it ships for macOS, Android or Linux on ARM64.
# About four minutes on six cores, so checkouts make it once.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../once-macos.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/toolchains/compiler-without-option-files.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cache/build-once.cmake")

# Sets <out> to the folder with the headers of the DXC that the client loads: those of the sources it is built from, or of
# the release for Linux.
function(scfa_dxc_headers out)
  if(SCFA_PLATFORM_LINUX AND NOT SCFA_PLATFORM_ANDROID AND SCFA_ARCH_X64)
    set(${out} "${SCFA_DEPENDENCIES_DIR}/dxc-linux/include" PARENT_SCOPE)
  else() # built from its source: no build of it ships for the other systems here
    set(${out} "${SCFA_DEPENDENCIES_DIR}/dxc-source/include" PARENT_SCOPE)
  endif()
endfunction()

# DXC for this architecture and oldest macOS, which DxcGlue.cpp loads from beside the executable.
function(_scfa_build_dxc_on_macos)
  scfa_take_compiler_option()
  scfa_once_on_macos(_scfa_macos_sdk _scfa_macos_environment _scfa_macos_tools)
  # Its messages hold the names of its sources, which may not name this checkout either.
  set(_scfa_dxc_flags "${SCFA_COMPILER_OPTION} ${SCFA_MACOS_LINKER_OPTION} -w \"-ffile-prefix-map=${SCFA_DEPENDENCIES_DIR}/=dependencies/\" \"-ffile-prefix-map=<WORK>/=\"")
  scfa_build_once(scfa_dxc_build
    NAME dxc
    TITLE "DXC, the shader compiler"
    FOLDER "${_scfa_dxc_prefix}"
    FILES libdxcompiler.dylib
    COMMAND "${CMAKE_COMMAND}" -G "${_scfa_dxc_generator}" "-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
      -S "${SCFA_DEPENDENCIES_DIR}/dxc-source" -B . ${_scfa_dxc_options}
      "-DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}" "-DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}"
      "-DCMAKE_AR=${CMAKE_AR}" "-DCMAKE_RANLIB=${CMAKE_RANLIB}"
      "-DCMAKE_C_FLAGS=${_scfa_dxc_flags}" "-DCMAKE_CXX_FLAGS=${_scfa_dxc_flags}"
      "-DCMAKE_OSX_SYSROOT=${_scfa_macos_sdk}"
      "-DCMAKE_OSX_ARCHITECTURES=${CMAKE_OSX_ARCHITECTURES}"
      "-DCMAKE_OSX_DEPLOYMENT_TARGET=${CMAKE_OSX_DEPLOYMENT_TARGET}"
      # The system's Python, which comes with the SDK and changes only with it.
      -DPython3_EXECUTABLE=/usr/bin/python3
      # Nothing else that this computer has: no library of a package manager, no commit of the repository around it.
      "-DCMAKE_IGNORE_PREFIX_PATH=/opt/homebrew;/usr/local;/opt/local;/sw"
      -DCMAKE_DISABLE_FIND_PACKAGE_LibXml2=ON -DCMAKE_DISABLE_FIND_PACKAGE_MetalIRConverter=ON
      -DHLSL_SUPPORT_QUERY_GIT_COMMIT_INFO=OFF
    COMMAND "${CMAKE_COMMAND}" --build . --target dxcompiler --parallel <JOBS>
    COMMAND "${CMAKE_COMMAND}" -E copy lib/libdxcompiler.dylib <RESULT>
    ENVIRONMENT ${_scfa_macos_environment}
      PYTHONDONTWRITEBYTECODE=1 # nothing into the sources
      FORCED_BUILD_VERSION_DESCRIPTION=scfa-re # SPIRV-Tools otherwise names a commit or the time
    INPUTS "${SCFA_DEPENDENCIES_DIR}/dxc-source" "${SCFA_DEPENDENCIES_DIR}/dxc-spirv-headers"
      "${SCFA_DEPENDENCIES_DIR}/dxc-spirv-tools" "${SCFA_DEPENDENCIES_DIR}/dxc-directx-headers" ${_scfa_macos_tools}
    ASK "${CMAKE_LINKER}" -v
    ASK "${CMAKE_COMMAND}" --version
    ASK /usr/bin/python3 --version)
endfunction()

# DXC's build runs its table generators, so a cross build takes them from a build for the build machine, as
# DXC's own ARM64 builds do (utils/hct/hctbuild.cmd: LLVM_TABLEGEN, CLANG_TABLEGEN). No toolchain file there:
# the build machine's own compiler.
# The library exports what dxcompiler.dll does (DXCompiler.def: DxcCreateInstance, DxcCreateInstance2); the static
# libraries' symbols, the C++ library's among them, stay its own. The app packages it beside the client, where
# DxcGlue.cpp finds it on the library path.
function(_scfa_build_dxc_for_android)
  # -g0: the NDK's toolchain asks for debug information, 400 MB of it here, and the app's build takes it out again.
  scfa_setting_options(_scfa_no_file no-configuration-file "${SCFA_SETTINGS_PLACE}") # no option of this computer
  set(_scfa_dxc_flags "${_scfa_no_file} -w -g0 \"-ffile-prefix-map=${SCFA_DEPENDENCIES_DIR}/=dependencies/\" \"-ffile-prefix-map=<WORK>/=\"")
  scfa_build_once(scfa_dxc_build
    NAME dxc
    TITLE "DXC, the shader compiler"
    FOLDER "${_scfa_dxc_prefix}"
    FILES libdxcompiler.so
    COMMAND "${CMAKE_COMMAND}" -G "${_scfa_dxc_generator}" "-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
      -S "${SCFA_DEPENDENCIES_DIR}/dxc-source" -B host ${_scfa_dxc_options} -DENABLE_SPIRV_CODEGEN=OFF
    COMMAND "${CMAKE_COMMAND}" --build host --target llvm-tblgen clang-tblgen --parallel <JOBS>
    # DXC for the device with this build's toolchain (the NDK, the ABI, the API level and the C++ library), and the
    # build machine's table generators: DXC's cross build doesn't configure a native build of its own.
    COMMAND "${CMAKE_COMMAND}" -G "${_scfa_dxc_generator}" "-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
      -S "${SCFA_DEPENDENCIES_DIR}/dxc-source" -B device ${_scfa_dxc_options}
      "-DCMAKE_TOOLCHAIN_FILE=${CMAKE_TOOLCHAIN_FILE}" "-DSCFA_ANDROID_NDK=${SCFA_ANDROID_NDK}"
      "-DCMAKE_C_FLAGS=${_scfa_dxc_flags}" "-DCMAKE_CXX_FLAGS=${_scfa_dxc_flags}"
      "-DLLVM_NATIVE_BUILD=<WORK>/host"
      "-DLLVM_TABLEGEN=<WORK>/host/bin/llvm-tblgen" "-DCLANG_TABLEGEN=<WORK>/host/bin/clang-tblgen"
      -DHLSL_SUPPORT_QUERY_GIT_COMMIT_INFO=OFF
      -DCMAKE_SHARED_LINKER_FLAGS=-Wl,--exclude-libs,ALL
    COMMAND "${CMAKE_COMMAND}" --build device --target dxcompiler --parallel <JOBS>
    COMMAND "${CMAKE_COMMAND}" -E copy device/lib/libdxcompiler.so <RESULT>
    ENVIRONMENT PATH=/usr/bin:/bin:/usr/sbin:/sbin LC_ALL=C
      PYTHONDONTWRITEBYTECODE=1 # nothing into the sources
      FORCED_BUILD_VERSION_DESCRIPTION=scfa-re # SPIRV-Tools otherwise names a commit or the time
    # The NDK, two gigabytes, by the file that names its version.
    INPUTS "${SCFA_DEPENDENCIES_DIR}/dxc-source" "${SCFA_DEPENDENCIES_DIR}/dxc-spirv-headers"
      "${SCFA_DEPENDENCIES_DIR}/dxc-spirv-tools" "${SCFA_DEPENDENCIES_DIR}/dxc-directx-headers"
      "${PROJECT_SOURCE_DIR}/cmake/base/toolchains" "${SCFA_ANDROID_NDK}/source.properties"
    ASK "${CMAKE_COMMAND}" -E echo "for Android ${SCFA_ANDROID_API_LEVEL}"
    ASK cc --version # the build machine's own compilers, which make the table generators
    ASK c++ --version
    ASK "${CMAKE_COMMAND}" --version)
endfunction()

# DXC for Linux on ARM64: built for the computer that builds, with this build's toolchain. The library exports what
# dxcompiler.dll does (DXCompiler.def: DxcCreateInstance, DxcCreateInstance2); the static libraries' symbols, the C++
# library's among them, stay its own. Options named here take the place of the toolchain file's own, so those stand here
# too.
function(_scfa_build_dxc_on_linux)
  scfa_build_once(scfa_dxc_build
    NAME dxc
    TITLE "DXC, the shader compiler"
    FOLDER "${_scfa_dxc_prefix}"
    FILES libdxcompiler.so
    COMMAND "${CMAKE_COMMAND}" -G "${_scfa_dxc_generator}" "-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
      -S "${SCFA_DEPENDENCIES_DIR}/dxc-source" -B . ${_scfa_dxc_options}
      "-DCMAKE_TOOLCHAIN_FILE=${CMAKE_TOOLCHAIN_FILE}" "-DSCFA_LINUX_LLVM_ROOT=${SCFA_LINUX_LLVM_ROOT}"
      "-DSCFA_CXX_LIBRARY=${SCFA_CXX_LIBRARY}"
      "-DCMAKE_CXX_FLAGS=-w ${CMAKE_CXX_FLAGS_INIT}"
      "-DCMAKE_SHARED_LINKER_FLAGS=${CMAKE_SHARED_LINKER_FLAGS_INIT} -Wl,--exclude-libs,ALL"
      -DHLSL_SUPPORT_QUERY_GIT_COMMIT_INFO=OFF
    COMMAND "${CMAKE_COMMAND}" --build . --target dxcompiler --parallel <JOBS>
    COMMAND "${CMAKE_COMMAND}" -E copy lib/libdxcompiler.so <RESULT>
    ENVIRONMENT PYTHONDONTWRITEBYTECODE=1 # nothing into the sources
      FORCED_BUILD_VERSION_DESCRIPTION=scfa-re # SPIRV-Tools otherwise names a commit or the time
    # The bundle the child is handed is an input of its key: another bundle must not reuse this DXC.
    INPUTS "${SCFA_DEPENDENCIES_DIR}/dxc-source" "${SCFA_DEPENDENCIES_DIR}/dxc-spirv-headers"
      "${SCFA_DEPENDENCIES_DIR}/dxc-spirv-tools" "${SCFA_DEPENDENCIES_DIR}/dxc-directx-headers"
      "${SCFA_CXX_LIBRARY}"
    ASK "${CMAKE_CXX_COMPILER}" --version
    ASK "${CMAKE_COMMAND}" --version)
endfunction()

# The targets scfa_dxc_build and scfa_dxc: the library, and its copy beside the programs, from where they load it and the
# app takes it. The copy is a step of its own, which follows the library: after the link of the client a new DXC would stay
# behind until something else links it.
function(scfa_add_dxc)
  # Microsoft ships its shader compiler for Linux on x86-64 alone: for every other system here it is built from its source.
  if(SCFA_PLATFORM_LINUX AND NOT SCFA_PLATFORM_ANDROID AND SCFA_ARCH_X64)
    set(_scfa_dxc_from_source OFF)
  else()
    set(_scfa_dxc_from_source ON)
  endif()
  if(SCFA_PLATFORM_MACOS)
    set(name libdxcompiler.dylib)
  elseif(_scfa_dxc_from_source)
    set(name libdxcompiler.so)
  else()
    return() # the release for Linux on x86-64
  endif()
  set(_scfa_dxc_prefix "${PROJECT_BINARY_DIR}/deps/dxc")
  set(_scfa_dxc_options
    -C "${SCFA_DEPENDENCIES_DIR}/dxc-source/cmake/caches/PredefinedParams.cmake"
    -DCMAKE_BUILD_TYPE=Release
    "-DDXC_SPIRV_HEADERS_DIR=${SCFA_DEPENDENCIES_DIR}/dxc-spirv-headers"
    "-DDXC_SPIRV_TOOLS_DIR=${SCFA_DEPENDENCIES_DIR}/dxc-spirv-tools"
    "-DDIRECTX_HEADER_INCLUDE_DIR=${SCFA_DEPENDENCIES_DIR}/dxc-directx-headers/include"
    -DLLVM_ENABLE_ASSERTIONS=OFF -DSPIRV_BUILD_TESTS=OFF -DSPIRV_SKIP_TESTS=ON -DHLSL_INCLUDE_TESTS=OFF
    -DLLVM_INCLUDE_TESTS=OFF -DCLANG_INCLUDE_TESTS=OFF
    # The sources hold no repository of their own (the one around them is this one): the release's version and its
    # generated sources as released.
    -DLLVM_APPEND_VC_REV=OFF -DHLSL_ENABLE_FIXED_VER=ON -DHLSL_DISABLE_SOURCE_GENERATION=ON
    # What DXC's generators write stays unformatted: a clang-format on the build machine would take this repository's
    # .clang-format, which an older one refuses, and DXC stops when the result differs from its own sources.
    -DCLANG_FORMAT_EXE=
    # DXC is a pinned dependency: its own warnings stay out of the build log, as FFmpeg's do.
    -DCMAKE_CXX_FLAGS=-w -DCMAKE_C_FLAGS=-w)
  string(REPLACE " Multi-Config" "" _scfa_dxc_generator "${CMAKE_GENERATOR}") # one configuration, and one place for it
  if(SCFA_PLATFORM_MACOS)
    _scfa_build_dxc_on_macos()
  elseif(SCFA_PLATFORM_ANDROID)
    _scfa_build_dxc_for_android()
  else()
    _scfa_build_dxc_on_linux()
  endif()
  add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${name}"
    COMMAND "${CMAKE_COMMAND}" -E copy "${_scfa_dxc_prefix}/result/${name}" "${CMAKE_CURRENT_BINARY_DIR}/${name}"
    DEPENDS scfa_dxc_build "${_scfa_dxc_prefix}/result/${name}"
    VERBATIM)
  add_custom_target(scfa_dxc DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/${name}")
  set_target_properties(scfa_dxc PROPERTIES SCFA_FILE "${CMAKE_CURRENT_BINARY_DIR}/${name}")
endfunction()

# Lets <program> be linked after the copy, where there is one, instead of depending on its target: its own sources need not
# wait for DXC. https://github.com/Draiget/scfa-re/issues/645
function(scfa_link_after_dxc program)
  if(NOT TARGET scfa_dxc)
    return()
  endif()
  get_target_property(file scfa_dxc SCFA_FILE)
  set_property(TARGET ${program} APPEND PROPERTY LINK_DEPENDS "${file}")
  if(NOT CMAKE_GENERATOR MATCHES "^Ninja") # the others know the order of targets only
    add_dependencies(${program} scfa_dxc)
  endif()
endfunction()
