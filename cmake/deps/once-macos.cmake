include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What decides a library that a Mac's checkouts make once (cmake/cache/build-once.cmake): FFmpeg and DXC, which take minutes.
# They get the compiler of this build and the system's tools, nothing else of the user's PATH, and all that decides what
# those do is in the digest.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

# Sets <sdk> to the SDK, <environment> to the variables that such a build sees and <tools> to the files for its digest.
function(scfa_once_on_macos sdk environment tools)
  set(_scfa_macos_sdk "${CMAKE_OSX_SYSROOT}")
  if(NOT _scfa_macos_sdk)
    # Empty in a build folder that was configured without the value of the toolchain file. The same SDK then.
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=SDKROOT xcrun --show-sdk-path
      OUTPUT_VARIABLE _scfa_macos_sdk OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
  endif()
  execute_process(COMMAND "${CMAKE_C_COMPILER}" -print-resource-dir # its own headers
    OUTPUT_VARIABLE _scfa_macos_resources OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
  set(_scfa_macos_environment PATH=/usr/bin:/bin:/usr/sbin:/sbin LC_ALL=C
    "SDKROOT=${_scfa_macos_sdk}" # for helper programs that are compiled without the options below
    ZERO_AR_DATE=1) # Apple's ar and ranlib otherwise write the time into a library
  if(DEFINED ENV{DEVELOPER_DIR}) # the Xcode of the compiler where another one is active (cmake/base/xcode.cmake)
    list(APPEND _scfa_macos_environment "DEVELOPER_DIR=$ENV{DEVELOPER_DIR}")
  endif()
  # The SDK, a gigabyte, by the two files that name its version and its build: its path can stay when Xcode updates it.
  set(_scfa_macos_tools "${CMAKE_C_COMPILER}" "${_scfa_macos_resources}" "${CMAKE_AR}" "${CMAKE_RANLIB}" "${CMAKE_NM}"
    "${_scfa_macos_sdk}/SDKSettings.json" "${_scfa_macos_sdk}/System/Library/CoreServices/SystemVersion.plist")
  set(${sdk} "${_scfa_macos_sdk}" PARENT_SCOPE)
  set(${environment} "${_scfa_macos_environment}" PARENT_SCOPE)
  set(${tools} "${_scfa_macos_tools}" PARENT_SCOPE)
endfunction()
