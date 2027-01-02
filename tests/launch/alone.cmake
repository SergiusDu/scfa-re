include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Reads files that only one system or one toolchain reads, each before any other, on whatever system the tests run:
# cmake -DCASE=linux|ndk|environment -P tests/launch/alone.cmake. For BuildRules.cpp beside it; it writes nothing. A variable
# that nobody has set stops it, as cmake/base/least.cmake says, so it has to start in the checkout.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#old-ways
cmake_path(SET SCFA_ROOT NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..")
if(CASE STREQUAL "linux") # cmake/launch/check-presets.cmake reads it alone, to learn what a container may use
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/systems/linux.cmake")
elseif(CASE STREQUAL "environment") # who starts it sets SCFA_TEST_EMPTY to nothing and SCFA_TEST_FULL to "full"
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/environment.cmake")
  scfa_environment(empty SCFA_TEST_EMPTY)
  scfa_environment(full SCFA_TEST_FULL)
  scfa_environment(none SCFA_TEST_NONE)
  if(DEFINED ENV{SCFA_TEST_EMPTY})
    message("a variable that is set to nothing")
  endif()
  message("read: '${empty}' '${full}' '${none}'")
else()
  cmake_path(IS_PREFIX CMAKE_CURRENT_SOURCE_DIR "${CMAKE_CURRENT_LIST_FILE}" NORMALIZE sees)
  message("CMake looks for unset variables of these files: ${sees}")
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/glob.cmake")
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/toolchains/ndk.cmake")
  foreach(name IN ITEMS ANDROID_HOME ANDROID_SDK_ROOT LOCALAPPDATA HOME ANDROID_NDK_ROOT ANDROID_NDK_HOME)
    set(ENV{${name}} "${CMAKE_CURRENT_LIST_DIR}/no-such-folder") # each of them is read, and none has an NDK
  endforeach()
  scfa_find_android_ndk(ndk)
  message("NDK: '${ndk}'")
endif()
message("it went on")
