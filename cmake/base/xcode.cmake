include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/827
#
# Finds an Xcode whose macOS SDK is new enough. A Mac can have several, and the active one is not always the newest.
#
#   scfa_use_xcode(<oldest> [RELEASED])       this CMake and what it starts use an Xcode with the macOS SDK <oldest> or newer:
#                                           the active one, else the newest that there is. Without one nothing changes.
#                                           With RELEASED only that very SDK counts, for a package with a release's version
#                                           Each link starts the linker of that Xcode, whatever PATH has first
#   scfa_find_xcode(<out> <others> <version> [RELEASED])   the developer folder of the newest one that has <version> or
#                                           newer, "" without one, and the others with their versions, for people
#   scfa_sdk_version(<out> <sdk>)          the version of the SDK in the folder <sdk>, "" when it does not say
#   scfa_set_macos_sysroot()               uses the SDK beside the linker unless a path was set for this build
#
# Which one is active stays as it is: that is a setting of the whole computer, and needs an administrator.
include("${CMAKE_CURRENT_LIST_DIR}/run/run.cmake")


function(scfa_sdk_version out sdk)
  set(${out} "" PARENT_SCOPE)
  if(EXISTS "${sdk}/SDKSettings.json")
    file(READ "${sdk}/SDKSettings.json" text)
    string(JSON version ERROR_VARIABLE wrong GET "${text}" Version)
    if(version MATCHES "^[0-9.]+$")
      set(${out} "${version}" PARENT_SCOPE)
    endif()
  endif()
endfunction()

# Sets <out> to the SDK path for <folder>, or for the active Xcode when <folder> is empty.
function(_scfa_sdk_path out folder)
  set(where "")
  if(folder)
    set(where "DEVELOPER_DIR=${folder}")
  endif()
  # Without SDKROOT: one that another tool left in the environment can name another Xcode's SDK.
  scfa_ask(sdk WHY "where the SDK of this Xcode is" EACH_END_BECAUSE "one without an SDK fits nothing, and the next is asked"
    COMMAND "${CMAKE_COMMAND}" -E env --unset=SDKROOT ${where} xcrun --show-sdk-path ERROR_QUIET)
  set(${out} "${sdk}" PARENT_SCOPE)
endfunction()

function(_scfa_sdk_of out folder)
  _scfa_sdk_path(sdk "${folder}")
  scfa_sdk_version(version "${sdk}")
  set(${out} "${version}" PARENT_SCOPE)
endfunction()

function(scfa_set_macos_sysroot)
  get_property(description CACHE CMAKE_OSX_SYSROOT PROPERTY HELPSTRING)
  if(CMAKE_OSX_SYSROOT)
    # Older builds saved the chosen path. These cache descriptions identify that automatic choice.
    if(NOT CMAKE_OSX_SYSROOT STREQUAL "$CACHE{CMAKE_OSX_SYSROOT}" OR NOT "${description}" MATCHES
      "^The macOS SDK, from (the active Xcode|the compiler's Xcode) or Command Line Tools$")
      return()
    endif()
  endif()
  _scfa_sdk_path(sdk "")
  if(NOT IS_DIRECTORY "${sdk}")
    message(FATAL_ERROR "xcrun names no macOS SDK: reinstall Xcode or the Command Line Tools (xcode-select --install), "
                        "or name one with -DCMAKE_OSX_SYSROOT=<path>")
  endif()
  # Resolve the default again on each configure so it follows the selected Xcode's linker.
  set(CMAKE_OSX_SYSROOT "" CACHE PATH "The macOS SDK to use in place of Xcode's default SDK" FORCE)
  set(CMAKE_OSX_SYSROOT "${sdk}" PARENT_SCOPE)
endfunction()

# Sets <out> to ON when the SDK <has> will do for <version>.
function(_scfa_sdk_fits out has version exact)
  set(${out} OFF PARENT_SCOPE)
  if(has AND (has VERSION_EQUAL version OR (NOT exact AND has VERSION_GREATER version)))
    set(${out} ON PARENT_SCOPE)
  endif()
endfunction()

function(scfa_find_xcode out others version)
  cmake_parse_arguments(of RELEASED "" "" ${ARGN})
  file(GLOB folders "/Applications/Xcode*.app/Contents/Developer")
  list(SORT folders COMPARE NATURAL ORDER DESCENDING)
  set(seen "")
  foreach(folder IN LISTS folders ITEMS /Library/Developer/CommandLineTools)
    _scfa_sdk_of(has "${folder}")
    _scfa_sdk_fits(fits "${has}" "${version}" "${of_RELEASED}")
    if(fits)
      set(${out} "${folder}" PARENT_SCOPE)
      return()
    elseif(has)
      string(REPLACE "/Contents/Developer" "" name "${folder}")
      list(APPEND seen "${name} has ${has}")
    endif()
  endforeach()
  list(JOIN seen ", " seen)
  set(${out} "" PARENT_SCOPE)
  set(${others} "${seen}" PARENT_SCOPE)
endfunction()

function(_scfa_choose_xcode oldest)
  cmake_parse_arguments(of RELEASED "" "" ${ARGN})
  _scfa_sdk_of(active "")
  _scfa_sdk_fits(fits "${active}" "${oldest}" "${of_RELEASED}")
  if(fits)
    return()
  endif()
  scfa_find_xcode(folder others "${oldest}" ${ARGN})
  if(folder)
    set(ENV{DEVELOPER_DIR} "${folder}")
    message(NOTICE "NOTE: This build uses ${folder}: the active Xcode has the macOS SDK ${active}, and the build needs ${oldest}.")
  endif()
endfunction()

function(scfa_use_xcode oldest)
  _scfa_choose_xcode("${oldest}" ${ARGN})
  # Clang alone would take the first ld of PATH and say nothing: https://github.com/Draiget/scfa-re/issues/1256
  scfa_ask(ld WHY "where the linker of this Xcode is" ENDS 0 1 72 # 72: this Xcode has none
    COMMAND "${CMAKE_COMMAND}" -E env --unset=SDKROOT xcrun --find ld ERROR_QUIET)
  if(NOT EXISTS "${ld}")
    scfa_fault(compiler-not-pinned FOUND "xcrun names no linker" NEEDED "the ld of the selected Xcode"
      NEXT "Reinstall Xcode or the Command Line Tools (xcode-select --install)")
  endif()
  # Not by --ld-path: CMake 4.5 takes that word for the linker's own command, no longer knows the linker, and leaves out what
  # it would give it, the strict -fatal_warnings too. The trial of the compiler by CMake needs -pthread.
  cmake_path(GET ld PARENT_PATH programs)
  set(SCFA_MACOS_LINKER_OPTION "-B${programs}" PARENT_SCOPE) # for what builds itself: cmake/deps/ffmpeg, cmake/deps/dxc
  foreach(kind IN ITEMS EXE SHARED MODULE)
    set(CMAKE_${kind}_LINKER_FLAGS_INIT "-pthread \"-B${programs}\"" PARENT_SCOPE)
  endforeach()
endfunction()
