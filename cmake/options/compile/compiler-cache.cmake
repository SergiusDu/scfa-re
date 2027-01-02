include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# SCFA_COMPILER_CACHE: takes each object that was compiled before from ccache instead of compiling it again, in every
# checkout and build folder of this user. Without ccache the build is the same, only slower.
# Include this before the first target.
#
# The launcher is ccache itself, with the settings of cmake/settings/compiler-cache.cmake as words before the compiler.
# No program or script of ours stands between CMake and the compiler.
#
# What is saved, how it was measured and what guards it:
# https://github.com/Draiget/scfa-re/blob/master/docs/reference/SWITCHES.md#compiler-cache
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../named-options.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/glob.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cache/compiled-objects-by-kind.cmake")

# Sets <out> to the files that decide an object beside the program <compiler>: the libraries that hold most of a clang from
# a package of LLVM, what its sanitizers leave out, and the description of the <sdk> of macOS, whose version is in every
# object. Its headers count by their text. The names are those of the computer that compiles, whatever it compiles for.
function(scfa_files_beside_the_compiler out compiler sdk)
  file(REAL_PATH "${compiler}" program)
  cmake_path(GET program PARENT_PATH folder)
  cmake_path(GET folder PARENT_PATH root)
  scfa_glob_pattern(pattern "${root}")
  file(GLOB found "${pattern}/lib/clang/*/share/*_ignorelist.txt")
  foreach(library IN ITEMS libLLVM libclang-cpp)
    file(GLOB of_library "${pattern}/lib/${library}*.dylib" "${pattern}/lib/${library}*.so*" "${pattern}/bin/${library}*.dll")
    list(APPEND found ${of_library})
  endforeach()
  if(sdk AND EXISTS "${sdk}/SDKSettings.json")
    list(APPEND found "${sdk}/SDKSettings.json")
  endif()
  set(files "")
  foreach(file IN LISTS found)
    file(REAL_PATH "${file}" file)
    list(APPEND files "${file}")
  endforeach()
  list(REMOVE_DUPLICATES files)
  set(${out} "${files}" PARENT_SCOPE)
endfunction()

# Sets <out> to what extra_files_to_hash of ccache gets for <file>...: they count in every object as the compiler does.
function(_scfa_files_that_ccache_counts out)
  if(NOT CMAKE_HOST_WIN32)
    list(JOIN ARGN ":" counted)
    set(${out} "${counted}" PARENT_SCOPE)
    return()
  endif()
  # Windows divides a list of paths by a semicolon, as CMake divides its own. So ccache gets one file with the digests, and
  # a file that changes makes the build configure again.
  set(digests "")
  foreach(file IN LISTS ARGN)
    file(SHA256 "${file}" digest)
    string(APPEND digests "${digest}\n")
  endforeach()
  set_property(DIRECTORY "${PROJECT_SOURCE_DIR}" APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${ARGN})
  set(counted "${PROJECT_BINARY_DIR}/CMakeFiles/ScfaCompared.txt")
  scfa_write("${counted}" CONTENT "${digests}" WHY "ccache on Windows takes one file with the digests of what decides an object")
  set(${out} "${counted}" PARENT_SCOPE)
endfunction()

# Sets <out> to the launcher for a `make` that runs the C compiler, as words for a shell; "" without the cache.
function(scfa_launcher_for_make out)
  set(words "")
  if("namespace=scfa-re" IN_LIST CMAKE_C_COMPILER_LAUNCHER)
    set(words ${CMAKE_C_COMPILER_LAUNCHER})
    list(TRANSFORM words REPLACE "'" "'\\\\''")
    list(TRANSFORM words REPLACE "(.+)" "'\\1'")
    list(JOIN words " " words)
  endif()
  set(${out} "${words}" PARENT_SCOPE)
endfunction()

# Sets <out> to what each <placeholder> <folder>... of the rows stands for. The checkout and the build folder are named by what
# they are, so the text is the same in every checkout, and any other folder by its path.
function(_scfa_meaning_of_folders out)
  file(REAL_PATH "${PROJECT_SOURCE_DIR}" source)
  file(REAL_PATH "${PROJECT_BINARY_DIR}" build)
  set(lines "")
  while(ARGN)
    list(POP_FRONT ARGN placeholder folder)
    file(REAL_PATH "${folder}" whole BASE_DIRECTORY "${build}")
    if(whole STREQUAL source)
      set(whole "the checkout")
    elseif(whole STREQUAL build)
      set(whole "the build folder")
    endif()
    if(NOT IS_ABSOLUTE "${folder}")
      string(APPEND whole ", as seen from the build folder")
    endif()
    list(APPEND lines "${placeholder}: ${whole}")
  endwhile()
  set(${out} "${lines}" PARENT_SCOPE)
endfunction()

# Sets <share> to the part of the limit that <mode> has, and <all> to the parts of all kinds that this computer can
# build. What a kind of build is stands in this layer, not in cmake/cache (docs/development/build/README.md#layers).
function(_scfa_shares_of_compiled_objects share all mode)
  get_property(modes GLOBAL PROPERTY SCFA_DIMENSION_MODE)
  set(parts 0)
  foreach(each IN LISTS modes)
    set(part 1)
    if(each MATCHES "^(DEV|PLAY|RELEASE)$") # daily work, and what is played
      set(part 2)
    endif()
    if(each STREQUAL mode)
      set(${share} ${part} PARENT_SCOPE)
    endif()
    math(EXPR parts "${parts} + ${part}")
  endforeach()
  set(targets 0)
  foreach(system IN LISTS SCFA_SYSTEMS)
    if((system STREQUAL "MACOS" AND NOT CMAKE_HOST_APPLE) OR (system STREQUAL "LINUX" AND NOT CMAKE_HOST_LINUX))
      continue() # these two are built only on themselves: CMakePresets.json
    endif()
    foreach(architecture IN LISTS SCFA_ARCHITECTURES)
      scfa_support_of(state _ ${system} ${architecture})
      if(NOT state STREQUAL "not built")
        math(EXPR targets "${targets} + 1")
      endif()
    endforeach()
  endforeach()
  math(EXPR parts "${parts} * ${targets}")
  set(${all} ${parts} PARENT_SCOPE)
endfunction()

function(scfa_prepare_compiler_cache)
  set(for_build CMAKE_DISABLE_PRECOMPILE_HEADERS CMAKE_C_COMPILER_LAUNCHER CMAKE_CXX_COMPILER_LAUNCHER
    CMAKE_OBJC_COMPILER_LAUNCHER CMAKE_OBJCXX_COMPILER_LAUNCHER)
  option(SCFA_COMPILER_CACHE "Take objects that were compiled before from ccache, when it is installed" OFF)
  # A preset of the launch commands promises the cache (launch-base of CMakePresets.json, on every system). Declared, so
  # that a configure which finds ccache, and never asks for the promise, does not refuse the preset's variable as unused.
  option(SCFA_COMPILER_CACHE_REQUIRED "Stop the configure when the compiler cache it was asked for is not there" OFF)

  # Every build, with the cache and without it: an object names its sources from the checkout on, what the build itself makes
  # from the build folder on, and no time. So it is the same in every checkout, and tells the player no folder of the computer
  # that made it. ccache gives the compiler the names as they are seen from the build folder, hence the second prefix, of
  # real paths: behind a link `..` leads elsewhere. Where two prefixes fit, the compiler takes the later one.
  file(REAL_PATH "${PROJECT_SOURCE_DIR}" _scfa_checkout)
  file(REAL_PATH "${PROJECT_BINARY_DIR}" _scfa_build)
  cmake_path(RELATIVE_PATH _scfa_checkout BASE_DIRECTORY "${_scfa_build}")
  # A source that uses a time does not compile. -Werror=date-time would let a dependency pass that has -w.
  set(_scfa_folders "<source>" "${PROJECT_SOURCE_DIR}" "<checkout>" "${_scfa_checkout}" "<build>" "${PROJECT_BINARY_DIR}")
  scfa_every_target_takes(compile object-folders object-time object-command WITH ${_scfa_folders})
  # The linker for Windows writes whole paths for the debugger, and would put the build folder before those names.
  cmake_path(NATIVE_PATH PROJECT_SOURCE_DIR _scfa_checkout)
  scfa_every_target_takes(link pdb-folder WITH "<source>" "${_scfa_checkout}")
  # A debugger looks for such names in the folder that it was started in. This file tells it where they are:
  # lldb -S <build folder>/lldbinit -- <program>
  scfa_write("${PROJECT_BINARY_DIR}/lldbinit" WHY "the debugger resolves source paths from the object cache" CONTENT
    "# Written by cmake/options/compile/compiler-cache.cmake: the folders of the files that the program names.\nsettings set target.source-map \".\" \"${PROJECT_SOURCE_DIR}\" \".\" \"${PROJECT_BINARY_DIR}\"\n")

  if(NOT SCFA_COMPILER_CACHE)
    if(SCFA_COMPILER_CACHE_REQUIRED)
      scfa_fault(cache-used FOUND "SCFA_COMPILER_CACHE is off, and SCFA_COMPILER_CACHE_REQUIRED is on"
        NEEDED "the compiler cache that the presets of the launch commands promise (CMakePresets.json)"
        NEXT "Turn SCFA_COMPILER_CACHE on, or configure with -DSCFA_COMPILER_CACHE_REQUIRED=OFF: every build then compiles everything again")
    endif()
    return(PROPAGATE ${for_build}) # a launcher of the developer's own stays
  endif()
  # A launcher of one's own that is ccache alone gets the settings below, as the launcher at the end is set for every
  # language; any other would compile without them, so the configure stops instead.
  set(_scfa_own_ccache "")
  foreach(_scfa_language C CXX)
    if(CMAKE_${_scfa_language}_COMPILER_LAUNCHER)
      set(_scfa_own "${CMAKE_${_scfa_language}_COMPILER_LAUNCHER}")
      list(LENGTH _scfa_own _scfa_own_count)
      cmake_path(GET _scfa_own FILENAME _scfa_own_name)
      string(REGEX REPLACE "[.]exe$" "" _scfa_own_name "${_scfa_own_name}")
      if(NOT _scfa_own_count EQUAL 1 OR NOT _scfa_own_name STREQUAL "ccache")
        scfa_fault(cache-used FOUND "CMAKE_${_scfa_language}_COMPILER_LAUNCHER=${_scfa_own} is not ccache alone, and SCFA_COMPILER_CACHE is on"
          NEEDED "ccache alone as the launcher, or no launcher of one's own"
          NEXT "Configure with ccache alone and the project gives it the settings of cmake/settings/compiler-cache.cmake, or with -DSCFA_COMPILER_CACHE=OFF and keep the launcher")
      endif()
      set(_scfa_own_ccache "${_scfa_own}")
    endif()
  endforeach()

  # What counts in every object beside the compiler and the text of the source. Of an option like -ffile-prefix-map ccache
  # compares only that it is there, and not what it says. That is in the first of these files: the rows, and what each folder
  # in them is. This file itself counts as it stands too: a comment in it compiles once again, and an option that no row
  # names cannot escape the key that way.
  set(_scfa_rows "${PROJECT_BINARY_DIR}/CMakeFiles/ScfaObjectRows.txt")
  _scfa_meaning_of_folders(_scfa_meaning ${_scfa_folders})
  scfa_write_rows("${_scfa_rows}" object-folders object-time object-command cache-text WITH ${_scfa_meaning})
  set(_scfa_compiler_files "")
  set(_scfa_sdk "")
  if(DEFINED CMAKE_OSX_SYSROOT) # only a build for Apple's systems has one
    set(_scfa_sdk "${CMAKE_OSX_SYSROOT}")
  endif()
  foreach(_scfa_language IN ITEMS C CXX OBJC OBJCXX) # the drivers can be of two compilers
    if(CMAKE_${_scfa_language}_COMPILER)
      list(GET CMAKE_${_scfa_language}_COMPILER 0 _scfa_driver) # options stand behind it until its language is enabled
      scfa_files_beside_the_compiler(_scfa_beside "${_scfa_driver}" "${_scfa_sdk}")
      list(APPEND _scfa_compiler_files ${_scfa_beside})
    endif()
  endforeach()
  list(REMOVE_DUPLICATES _scfa_compiler_files)
  _scfa_files_that_ccache_counts(_scfa_compared "${_scfa_rows}" "${CMAKE_CURRENT_FUNCTION_LIST_FILE}" ${_scfa_compiler_files})

  # The settings that decide which object is taken stand on ccache's command line, so that neither the environment nor a
  # configuration file changes them: cmake/settings/compiler-cache.cmake, with the reason of each.
  scfa_named_options(_scfa_ccache_settings cache cache-reads-all cache-knows-the-compiler cache-counts-all cache-prefix-cleared cache-time-macros
    cache-account cache-names cache-runs-the-compiler cache-own-files cache-of-its-own
    WITH "<compared>" "${_scfa_compared}" "<record>" "${PROJECT_BINARY_DIR}/record/ccache.log" "<source>" "${PROJECT_SOURCE_DIR}")
  file(MAKE_DIRECTORY "${PROJECT_BINARY_DIR}/record")

  # The path stays in the build folder: a configure from a program with another PATH must not change every command of the
  # build.
  include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../cache/find-ccache.cmake")
  set(_scfa_ccache "${_scfa_own_ccache}")
  if(NOT _scfa_ccache AND DEFINED SCFA_CCACHE)
    set(_scfa_ccache "${SCFA_CCACHE}")
  endif()
  set(_scfa_no_ccache "")
  scfa_find_ccache(_scfa_ccache _scfa_no_ccache)
  if(_scfa_ccache)
    string(CONCAT _scfa_kind "${CMAKE_HOST_SYSTEM_NAME}-${CMAKE_HOST_SYSTEM_PROCESSOR}/"
      "${SCFA_SETTINGS_SYSTEM}-${SCFA_SETTINGS_ARCHITECTURE}/${SCFA_MODE_USED}")
    set(_scfa_share "")
    _scfa_shares_of_compiled_objects(_scfa_share _scfa_all_parts "${SCFA_MODE_USED}")
    if(_scfa_share STREQUAL "" OR SCFA_SETTINGS_SYSTEM STREQUAL "" OR SCFA_SETTINGS_ARCHITECTURE STREQUAL "")
      scfa_fault(cache-used FOUND "a build for \"${SCFA_SETTINGS_SYSTEM} ${SCFA_SETTINGS_ARCHITECTURE} ${SCFA_MODE_USED}\""
        NEEDED "the system, the processor and the mode, which name the folder of its objects"
        NEXT "Prepare the compiler cache behind cmake/options/apply-settings.cmake")
    endif()
    scfa_folder_of_compiled_objects(_scfa_folder _scfa_limit "${_scfa_ccache}" ${_scfa_share} ${_scfa_all_parts} "${_scfa_kind}")
    set(_scfa_ccache_place "") # ccache's own settings name it
    if(_scfa_folder)
      scfa_named_options(_scfa_ccache_place cache cache-of-its-kind WITH "<folder>" "${_scfa_folder}" "<limit>" "${_scfa_limit}")
    endif()
    scfa_find_ccache(_scfa_ccache _scfa_no_ccache "${CMAKE_CXX_COMPILER}" "${PROJECT_BINARY_DIR}/CMakeFiles"
      ${_scfa_ccache_place} ${_scfa_ccache_settings})
  endif()
  set(SCFA_CCACHE "${_scfa_ccache}" CACHE FILEPATH "The ccache that SCFA_COMPILER_CACHE uses" FORCE)
  if(NOT SCFA_CCACHE)
    message(STATUS "No compiler cache: ${_scfa_no_ccache}")
    if(SCFA_COMPILER_CACHE_REQUIRED)
      scfa_fault(cache-used FOUND "no compiler cache: ${_scfa_no_ccache}"
        NEEDED "the compiler cache that the presets of the launch commands promise (CMakePresets.json)"
        NEXT "Install ccache, or configure with -DSCFA_COMPILER_CACHE_REQUIRED=OFF: every build then compiles everything again")
    endif()
    return(PROPAGATE ${for_build})
  endif()
  message(STATUS "Compiler cache: ${SCFA_CCACHE}")
  if(_scfa_folder)
    message(STATUS "The objects of this kind of build: ${_scfa_folder}, at most ${_scfa_limit} KiB")
  endif()

  # No precompiled header: it names the folder of its checkout, so ccache finds no object of a second folder through one.
  # https://github.com/Draiget/scfa-re/blob/master/docs/reference/SWITCHES.md#compiler-cache
  set(CMAKE_DISABLE_PRECOMPILE_HEADERS ON)

  scfa_every_target_takes(compile cache-text)
  foreach(_scfa_language C CXX OBJC OBJCXX)
    set(CMAKE_${_scfa_language}_COMPILER_LAUNCHER "${SCFA_CCACHE}" ${_scfa_ccache_place} ${_scfa_ccache_settings})
  endforeach()
  return(PROPAGATE ${for_build})
endfunction()
