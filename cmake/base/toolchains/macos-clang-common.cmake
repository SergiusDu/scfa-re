include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/271
#
# The tools for macOS: the LLVM of the other systems with the GNU driver, and Xcode's SDK, linker and signing.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md
#
#   SCFA_MACOS_LLVM_ROOT   the LLVM that runs on this computer; cmake/cache/bring-tools.cmake sets it before project()

include("${CMAKE_CURRENT_LIST_DIR}/compiler-without-option-files.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/scfa-legacy-names.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../tools/versions.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../run/environment.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../xcode.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../run/run.cmake")

# A Mac can have several Xcodes: one that is new enough is taken, also when an older one is active. Sets in the caller what
# the links of each target and CMake's own trials need of it.
function(_scfa_take_xcode)
  scfa_tool_of(oldest MACOS sdk RELEASE)
  set(released "")
  set(wanted "the newest Xcode, from the App Store or beside yours from https://xcodereleases.com")
  if(SCFA_TOOLS_OF_RELEASE OR SCFA_EXPECT_VERSION) # as scfa_at_least asks; the newest one can be what does not fit
    set(released RELEASED)
    string(CONCAT wanted "an Xcode with the macOS SDK ${oldest}, beside yours from https://xcodereleases.com, "
      "which names the SDK of each")
  endif()
  scfa_use_xcode("${oldest}" ${released})
  # An older linker may fail with a newer SDK, so take both from the selected Xcode by default.
  scfa_set_macos_sysroot()
  scfa_sdk_version(version "${CMAKE_OSX_SYSROOT}")
  scfa_at_least(MACOS sdk "${version}" "a macOS SDK" "${wanted}")
  return(PROPAGATE CMAKE_OSX_SYSROOT SCFA_MACOS_LINKER_OPTION
    CMAKE_EXE_LINKER_FLAGS_INIT CMAKE_SHARED_LINKER_FLAGS_INIT CMAKE_MODULE_LINKER_FLAGS_INIT)
endfunction()

# Sets <out> to what the compiler answers to --version, "" when no LLVM root is named.
function(_scfa_macos_clang_banner out)
  set(banner "")
  if(SCFA_MACOS_LLVM_ROOT)
    scfa_ask(banner WHY "which version the compiler has" EACH_END_BECAUSE "without a version it is refused as one that is too old"
      COMMAND "${SCFA_MACOS_LLVM_ROOT}/bin/clang++" --version ERROR_QUIET)
  endif()
  set(${out} "${banner}" PARENT_SCOPE)
endfunction()

# Chooses the tools for macOS on <processor>, including for CMake's test projects.
function(scfa_macos_toolchain processor)
  scfa_legacy_toolchain_names()
  scfa_take_compiler_option()
  set(CMAKE_SYSTEM_NAME Darwin PARENT_SCOPE)
  set(CMAKE_SYSTEM_PROCESSOR "${processor}" PARENT_SCOPE)
  set(CMAKE_OSX_ARCHITECTURES "${processor}" CACHE STRING "One architecture per build (cmake/base/platform.cmake)")
  scfa_tool_of(oldest MACOS oldest-macos RELEASE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "${oldest}" CACHE STRING "Oldest macOS the build runs on")
  _scfa_take_xcode()

  if(NOT DEFINED SCFA_MACOS_LLVM_ROOT) # a script that reads this file alone: refused below as a compiler without a version
    set(SCFA_MACOS_LLVM_ROOT "")
  endif()
  _scfa_macos_clang_banner(banner)
  scfa_clang_version(version "${banner}")
  scfa_at_least(MACOS llvm "${version}" "LLVM" "scfa fetch")
  # Its own, as Apple's read no object that this LLVM writes for the linker's optimization.
  set(CMAKE_AR "${SCFA_MACOS_LLVM_ROOT}/bin/llvm-ar" CACHE FILEPATH "Makes the libraries" FORCE)
  set(CMAKE_RANLIB "${SCFA_MACOS_LLVM_ROOT}/bin/llvm-ranlib" CACHE FILEPATH "Makes the libraries' index" FORCE)
  set(CMAKE_NM "${SCFA_MACOS_LLVM_ROOT}/bin/llvm-nm" CACHE FILEPATH "Lists names" FORCE)
  foreach(language IN ITEMS C OBJC)
    set(CMAKE_${language}_COMPILER "${SCFA_MACOS_LLVM_ROOT}/bin/clang" ${SCFA_COMPILER_OPTION} PARENT_SCOPE)
    set(CMAKE_${language}XX_COMPILER "${SCFA_MACOS_LLVM_ROOT}/bin/clang++" ${SCFA_COMPILER_OPTION} PARENT_SCOPE)
  endforeach()

  # A project of try_compile reads the toolchain file again.
  list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES SCFA_MACOS_LLVM_ROOT)
  list(REMOVE_DUPLICATES CMAKE_TRY_COMPILE_PLATFORM_VARIABLES)
  return(PROPAGATE CMAKE_TRY_COMPILE_PLATFORM_VARIABLES SCFA_MACOS_LLVM_ROOT CMAKE_OSX_SYSROOT SCFA_MACOS_LINKER_OPTION
    CMAKE_EXE_LINKER_FLAGS_INIT CMAKE_SHARED_LINKER_FLAGS_INIT CMAKE_MODULE_LINKER_FLAGS_INIT)
endfunction()
