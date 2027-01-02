include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Movies (moho/movie/sfd): the FFmpeg and the parts of it that Windows compiles too (Options.cmake). On Linux, macOS and
# Android its own configure and make build them as static libraries, with the pinned compiler and position-independent code
# for the executable. Everybody links the target scfa_ffmpeg.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include(ExternalProject)
include(ProcessorCount)
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/target.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/toolchains/compiler-without-option-files.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../once-macos.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cache/build-once.cmake")

# Sets for its caller _scfa_ffmpeg_cflags, _ldflags, _cross, the words for configure, and _cc, those for make alone.
function(_scfa_ffmpeg_flags sdk)
  scfa_take_compiler_option()
  set(_scfa_ffmpeg_cc "")
  scfa_options_for(_scfa_options compile ffmpeg FOR_ANOTHER_BUILD)
  list(JOIN _scfa_options " " _scfa_ffmpeg_cflags)
  # The rows for everything are not for it, but no file of this computer may decide what is in the library.
  scfa_setting_options(_scfa_no_file no-configuration-file "${SCFA_SETTINGS_PLACE}")
  string(APPEND _scfa_ffmpeg_cflags " ${_scfa_no_file}")
  if(SCFA_PLATFORM_MACOS)
    # The compiler's driver finds the SDK only through -isysroot (CMake passes CMAKE_OSX_SYSROOT to
    # its own targets, not to FFmpeg's configure); the same architecture and oldest macOS as the engine.
    set(_scfa_ffmpeg_target_flags "${SCFA_COMPILER_OPTION} ${SCFA_MACOS_LINKER_OPTION} -isysroot ${sdk} -arch ${CMAKE_OSX_ARCHITECTURES} -mmacosx-version-min=${CMAKE_OSX_DEPLOYMENT_TARGET}")
    # The library keeps these options and the names of its sources. Neither may name this checkout, which others share the
    # library with: a debugger finds the sources from the checkout's folder.
    string(APPEND _scfa_ffmpeg_cflags " ${_scfa_ffmpeg_target_flags}")
    string(APPEND _scfa_ffmpeg_cflags " -ffile-prefix-map=src/=dependencies/ffmpeg/ -ffile-compilation-dir=.")
    set(_scfa_ffmpeg_ldflags "${_scfa_ffmpeg_target_flags}")
    set(_scfa_ffmpeg_cross "")
  elseif(SCFA_PLATFORM_ANDROID)
    # A cross build for the NDK's target, ABI and API level (cmake/base/toolchains/android-common.cmake); configure's own
    # helper programs take the build host's compiler.
    string(APPEND _scfa_ffmpeg_cflags " --target=${CMAKE_C_COMPILER_TARGET}")
    # A user's checkouts share the library, as on the Mac.
    string(APPEND _scfa_ffmpeg_cflags " -ffile-prefix-map=src/=dependencies/ffmpeg/ -ffile-compilation-dir=.")
    set(_scfa_ffmpeg_ldflags "--target=${CMAKE_C_COMPILER_TARGET} ${_scfa_no_file}")
    set(_scfa_ffmpeg_cross --enable-cross-compile --target-os=android "--arch=${CMAKE_SYSTEM_PROCESSOR}")
    if(SCFA_ARCH_X64) # x86-64's inline assembly addresses FFmpeg's tables directly, which a shared library can't link
      list(APPEND _scfa_ffmpeg_cross --disable-inline-asm)
    endif()
  else()
    set(_scfa_ffmpeg_ldflags "${_scfa_no_file}")
    set(_scfa_ffmpeg_cross "")
  endif()
  if(NOT SCFA_PLATFORM_MACOS AND NOT SCFA_PLATFORM_ANDROID) # there a checkout takes the whole library that another one built
    # FFmpeg's files name no folder of this computer, like the engine's, and come from the compiler cache where there is one.
    # Only make gets that: configure asks the compiler itself, and writes its own words into the library.
    scfa_launcher_for_make(_scfa_ffmpeg_launcher)
    cmake_path(RELATIVE_PATH PROJECT_SOURCE_DIR BASE_DIRECTORY "${_scfa_ffmpeg_prefix}/build"
      OUTPUT_VARIABLE _scfa_from_ffmpeg)
    set(_scfa_ffmpeg_command "${_scfa_ffmpeg_launcher} '${CMAKE_C_COMPILER}'")
    # No map for src/: it would change __FILE__ in the library.
    foreach(_scfa_prefix "${PROJECT_SOURCE_DIR}/=" "${_scfa_from_ffmpeg}/=")
      string(APPEND _scfa_ffmpeg_command " '-ffile-prefix-map=${_scfa_prefix}'")
    endforeach()
    string(APPEND _scfa_ffmpeg_command " -ffile-compilation-dir=.")
    set(_scfa_ffmpeg_cc "CC=${_scfa_ffmpeg_command}" "AS=${_scfa_ffmpeg_command}") # the compiler is the assembler too
  endif()
  if("THINLTO" IN_LIST SCFA_SWITCHES_ON)
    scfa_setting_options(_scfa_ffmpeg_lto thinlto "${SCFA_SETTINGS_PLACE}")
    string(REGEX REPLACE "^-f" "--enable-" _scfa_ffmpeg_enable_lto "${_scfa_ffmpeg_lto}")
    list(APPEND _scfa_ffmpeg_cross "${_scfa_ffmpeg_enable_lto}")
    if(SCFA_PLATFORM_LINUX) # Android too
      string(APPEND _scfa_ffmpeg_ldflags " -fuse-ld=lld")
    endif()
  endif()
  foreach(name cflags ldflags cross cc)
    set(_scfa_ffmpeg_${name} "${_scfa_ffmpeg_${name}}" PARENT_SCOPE)
  endforeach()
endfunction()

# configure takes no tool whose path has a space, and writes each into the library: so it gets them by links in the folder
# that it runs in, tools0, tools1, ...: as many as the tools have folders.
# Sets <options> to the words that name them, and <links> to the commands that make the links.
function(_scfa_ffmpeg_tools options links)
  set(_scfa_ffmpeg_tools "")
  set(_scfa_ffmpeg_links "")
  set(_scfa_folders "")
  set(_scfa_ffmpeg_asks cc ar ranlib nm)
  set(_scfa_ffmpeg_programs "${CMAKE_C_COMPILER}" "${_scfa_ffmpeg_ar}" "${_scfa_ffmpeg_ranlib}" "${_scfa_ffmpeg_nm}")
  foreach(_scfa_option _scfa_path IN ZIP_LISTS _scfa_ffmpeg_asks _scfa_ffmpeg_programs)
    cmake_path(GET _scfa_path PARENT_PATH _scfa_folder)
    cmake_path(GET _scfa_path FILENAME _scfa_name)
    list(FIND _scfa_folders "${_scfa_folder}" _scfa_index)
    if(_scfa_index EQUAL -1)
      list(LENGTH _scfa_folders _scfa_index)
      list(APPEND _scfa_folders "${_scfa_folder}")
      list(APPEND _scfa_ffmpeg_links COMMAND ln -sfn "${_scfa_folder}" "tools${_scfa_index}")
    endif()
    list(APPEND _scfa_ffmpeg_tools "--${_scfa_option}=tools${_scfa_index}/${_scfa_name}")
  endforeach()
  set(${options} "${_scfa_ffmpeg_tools}" PARENT_SCOPE)
  set(${links} "${_scfa_ffmpeg_links}" PARENT_SCOPE)
endfunction()

# The target scfa_ffmpeg_build, which the checkouts of a user share: on a Mac, and where it is built for Android.
function(_scfa_build_ffmpeg_once)
  scfa_build_once(scfa_ffmpeg_build
    NAME ffmpeg
    TITLE "FFmpeg, the movie decoder"
    FOLDER "${PROJECT_BINARY_DIR}/deps/ffmpeg"
    # The headers that the engine includes: what includes them is compiled again in the build that brings new ones.
    FILES ${_scfa_ffmpeg_archives} include/libavcodec/avcodec.h include/libavformat/avformat.h
      include/libavutil/channel_layout.h include/libavutil/error.h include/libswresample/swresample.h
      include/libswscale/swscale.h
    # configure writes the path it was started with into the library and takes none with a space in it.
    COMMAND ln -s "${_scfa_ffmpeg}" src
    ${_scfa_ffmpeg_links}
    COMMAND src/configure ${_scfa_ffmpeg_options}
    COMMAND "${SCFA_MAKE}" -j<JOBS> ${_scfa_ffmpeg_archive_option}
    COMMAND "${SCFA_MAKE}" install-headers install-libs DESTDIR=<RESULT> ${_scfa_ffmpeg_archive_option}
    ENVIRONMENT ${_scfa_once_environment}
    INPUTS "${_scfa_ffmpeg}" ${_scfa_once_tools} ${_scfa_ffmpeg_archive_script}
    ASK "${CMAKE_COMMAND}" --version
    ${_scfa_once_asks}
    ASK "${SCFA_MAKE}" --version)
endfunction()

# The target scfa_ffmpeg_build on Linux; its result lies in <prefix>.
function(_scfa_build_ffmpeg prefix)
  ProcessorCount(jobs)
  if(jobs EQUAL 0)
    set(jobs 2)
  endif()
  list(TRANSFORM _scfa_ffmpeg_archives PREPEND "${prefix}/")
  ExternalProject_Add(scfa_ffmpeg_build
    SOURCE_DIR "${_scfa_ffmpeg}"
    BINARY_DIR "${prefix}/build"
    INSTALL_DIR "${prefix}"
    DOWNLOAD_COMMAND ""
    UPDATE_COMMAND ""
    # By a link, as on the Mac: its sources lie in the cache of all checkouts, whose path can have a space.
    CONFIGURE_COMMAND "${CMAKE_COMMAND}" -E create_symlink "${_scfa_ffmpeg}" src
    ${_scfa_ffmpeg_links}
    COMMAND src/configure ${_scfa_ffmpeg_options}
    BUILD_COMMAND "${SCFA_MAKE}" -j${jobs} ${_scfa_ffmpeg_cc} ${_scfa_ffmpeg_archive_option}
    INSTALL_COMMAND "${SCFA_MAKE}" install-headers install-libs DESTDIR=<INSTALL_DIR> ${_scfa_ffmpeg_archive_option}
    BUILD_BYPRODUCTS ${_scfa_ffmpeg_archives})
  # cmake/deps/dependencies.cmake writes this file with every release that it unpacks, so another one is built in a folder that
  # was kept. Sources that somebody put there by hand have none.
  set(_scfa_ffmpeg_pin "")
  if(EXISTS "${_scfa_ffmpeg}/.scfa-download")
    set(_scfa_ffmpeg_pin "${_scfa_ffmpeg}/.scfa-download")
  endif()
  ExternalProject_Add_StepDependencies(scfa_ffmpeg_build configure ${_scfa_ffmpeg_pin} ${_scfa_ffmpeg_archive_script})
  scfa_lost_files(_scfa_ffmpeg_lost scfa_ffmpeg_build "${prefix}" include lib)
  ExternalProject_Add_StepDependencies(scfa_ffmpeg_build install "${_scfa_ffmpeg_lost}")
  ExternalProject_Add_Step(scfa_ffmpeg_build list DEPENDEES install COMMAND ${_scfa_ffmpeg_lost_list})
endfunction()

function(scfa_add_ffmpeg)
  include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/Options.cmake")
  set(_scfa_ffmpeg "${SCFA_FFMPEG_DIR}")
  if(NOT EXISTS "${_scfa_ffmpeg}/configure")
    scfa_fault(made-files FOUND "FFmpeg sources not found in ${_scfa_ffmpeg} (cmake -DSCFA_DEPENDENCIES_ONLY=ffmpeg -P cmake/deps/dependencies.cmake)"
      NEEDED "the FFmpeg sources in ${_scfa_ffmpeg}" NEXT "Bring them with the command above")
  endif()
  find_program(SCFA_MAKE make REQUIRED)
  set(_scfa_ffmpeg_prefix "${PROJECT_BINARY_DIR}/deps/ffmpeg")
  set(_scfa_macos_sdk "")
  if(SCFA_PLATFORM_MACOS)
    string(APPEND _scfa_ffmpeg_prefix "/result")
    scfa_once_on_macos(_scfa_macos_sdk _scfa_once_environment _scfa_once_tools)
    list(APPEND _scfa_once_tools "${CMAKE_C_COMPILER_AR}" "${CMAKE_C_COMPILER_RANLIB}")
    set(_scfa_once_asks ASK "${CMAKE_LINKER}" -v)
  elseif(SCFA_PLATFORM_ANDROID)
    string(APPEND _scfa_ffmpeg_prefix "/result")
    set(_scfa_once_environment PATH=/usr/bin:/bin:/usr/sbin:/sbin LC_ALL=C)
    # The NDK, some gigabytes, by the file that names its release.
    set(_scfa_once_tools "${SCFA_ANDROID_NDK}/source.properties" "${PROJECT_SOURCE_DIR}/cmake/base/toolchains")
    set(_scfa_once_asks "")
    foreach(program IN ITEMS "${CMAKE_C_COMPILER}" "${CMAKE_AR}" "${CMAKE_RANLIB}" "${CMAKE_NM}"
        cc) # the build machine's own compiler, for the helper programs of configure
      list(APPEND _scfa_once_asks ASK "${program}" --version)
    endforeach()
  elseif("THINLTO" IN_LIST SCFA_SWITCHES_ON)
    string(APPEND _scfa_ffmpeg_prefix "-thinlto")
  endif()
  _scfa_ffmpeg_flags("${_scfa_macos_sdk}")
  set(_scfa_ffmpeg_archive_option "")
  set(_scfa_ffmpeg_archive_script "")
  set(_scfa_ffmpeg_ar "${CMAKE_AR}")
  set(_scfa_ffmpeg_ranlib "${CMAKE_RANLIB}")
  set(_scfa_ffmpeg_nm "${CMAKE_NM}")
  if("THINLTO" IN_LIST SCFA_SWITCHES_ON)
    set(_scfa_ffmpeg_archive_script "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/archive-movie-objects.cmake")
    set(_scfa_ffmpeg_ar "${CMAKE_C_COMPILER_AR}")
    set(_scfa_ffmpeg_ranlib "${CMAKE_C_COMPILER_RANLIB}")
    cmake_path(GET _scfa_ffmpeg_ar PARENT_PATH _scfa_ffmpeg_llvm_tools)
    set(_scfa_ffmpeg_nm "${_scfa_ffmpeg_llvm_tools}/llvm-nm${CMAKE_HOST_EXECUTABLE_SUFFIX}")
    set(_scfa_ffmpeg_archive_option
      "AR='${CMAKE_COMMAND}' '-DSCFA_STARTS_ELSEWHERE=FFmpeg make owns its archive inputs' -P '${_scfa_ffmpeg_archive_script}' -- '${_scfa_ffmpeg_ar}'")
  endif()
  _scfa_ffmpeg_tools(_scfa_ffmpeg_tools _scfa_ffmpeg_links)
  # configure writes its words into the library, so none names a folder of this computer: make install is told where to.
  set(_scfa_ffmpeg_options --prefix=/ ${_scfa_ffmpeg_cross} ${_scfa_ffmpeg_tools}
    --enable-pic --pkg-config=false
    "--extra-cflags=${_scfa_ffmpeg_cflags}" "--extra-ldflags=${_scfa_ffmpeg_ldflags}"
    ${SCFA_FFMPEG_OPTIONS})
  set(_scfa_ffmpeg_libs avformat avcodec swscale swresample avutil)
  list(TRANSFORM _scfa_ffmpeg_libs REPLACE "(.+)" "lib/lib\\1.a" OUTPUT_VARIABLE _scfa_ffmpeg_archives)
  if(SCFA_PLATFORM_MACOS OR SCFA_PLATFORM_ANDROID)
    _scfa_build_ffmpeg_once()
  else()
    _scfa_build_ffmpeg("${_scfa_ffmpeg_prefix}")
  endif()
  file(MAKE_DIRECTORY "${_scfa_ffmpeg_prefix}/include")
  scfa_target(scfa_ffmpeg KIND INTERFACE FOR "FFmpeg's libraries of the other systems, as the program takes them")
  foreach(_lib IN LISTS _scfa_ffmpeg_libs)
    add_library(scfa_ffmpeg_${_lib} STATIC IMPORTED)
    set_target_properties(scfa_ffmpeg_${_lib} PROPERTIES IMPORTED_LOCATION "${_scfa_ffmpeg_prefix}/lib/lib${_lib}.a")
    add_dependencies(scfa_ffmpeg_${_lib} scfa_ffmpeg_build)
    target_link_libraries(scfa_ffmpeg INTERFACE scfa_ffmpeg_${_lib})
  endforeach()
  target_include_directories(scfa_ffmpeg SYSTEM INTERFACE "${_scfa_ffmpeg_prefix}/include")
  target_link_libraries(scfa_ffmpeg INTERFACE m)
endfunction()
