include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The tools for Android: the NDK's clang, bionic and libc++, for the simulation on devices and the emulator and for the app.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md
#
# Android is Linux with another C library, so the top-level CMakeLists.txt builds the Linux project for it;
# SCFA_PLATFORM_ANDROID (cmake/base/platform.cmake, from the NDK's CMAKE_SYSTEM_NAME) selects what differs there. What the
# simulation's results depend on is in cmake/settings/exact.cmake, as for every system.
#
#   SCFA_ANDROID_NDK   the NDK's folder; without it ndk.cmake looks for one

include("${CMAKE_CURRENT_LIST_DIR}/scfa-legacy-names.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/compiler-without-option-files.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/ndk.cmake")

# Chooses the NDK for <abi>, including for CMake's test projects, and sets in the caller what the NDK's own toolchain file
# asks for. The caller includes that file by android-common.cmake: it sets what CMake reads, in the scope that it is read in.
function(scfa_android_toolchain abi)
  scfa_legacy_toolchain_names()
  scfa_choose_android_ndk()
  set(SCFA_ANDROID_ABI "${abi}")
  set(ANDROID_ABI "${abi}")
  set(ANDROID_PLATFORM "android-${SCFA_ANDROID_API_LEVEL}")
  set(ANDROID_STL c++_static)
  # A project of try_compile reads the toolchain file again.
  list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES SCFA_ANDROID_ABI SCFA_ANDROID_NDK)
  list(REMOVE_DUPLICATES CMAKE_TRY_COMPILE_PLATFORM_VARIABLES)
  return(PROPAGATE SCFA_ANDROID_ABI SCFA_ANDROID_NDK ANDROID_ABI ANDROID_PLATFORM ANDROID_STL
    CMAKE_TRY_COMPILE_PLATFORM_VARIABLES)
endfunction()
