include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Reads files that only one system or one toolchain reads, each before any other, on whatever system the tests run:
# cmake -DCASE=linux|ndk -P tests/launch/alone.cmake. For BuildRules.cpp beside it; it writes nothing. A configure reads
# those of a toolchain, and there a variable that nobody has set stops. It has to start in the checkout: CMake looks for
# such variables only in files below the folder where it started.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#old-ways
cmake_path(SET SCFA_ROOT NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..")
if(CASE STREQUAL "linux") # cmake/ScfaCheckPresets.cmake reads it alone, to learn what a container may use
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/systems/linux.cmake")
else()
  cmake_path(IS_PREFIX CMAKE_CURRENT_SOURCE_DIR "${CMAKE_CURRENT_LIST_FILE}" NORMALIZE sees)
  message("CMake looks for unset variables of these files: ${sees}")
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/ScfaStrict.cmake")
  scfa_strict()
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/ScfaGlob.cmake")
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/toolchains/ndk.cmake")
  foreach(name IN ITEMS ANDROID_HOME ANDROID_SDK_ROOT LOCALAPPDATA HOME ANDROID_NDK_ROOT ANDROID_NDK_HOME)
    set(ENV{${name}} "${CMAKE_CURRENT_LIST_DIR}/no-such-folder") # each of them is read, and none has an NDK
  endforeach()
  scfa_find_android_ndk(ndk)
  message("NDK: '${ndk}'")
endif()
message("it went on")
