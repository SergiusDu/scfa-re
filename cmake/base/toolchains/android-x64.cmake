# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Android x86_64, for the emulator. Its simulation runs the x87 helpers of the Linux x64 build, so it is checked against the
# same results before arm64 is. android-clang-common.cmake says with what.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md
#
#   cmake --preset android-x64-release && cmake --build --preset android-x64-release

include("${CMAKE_CURRENT_LIST_DIR}/../least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/android-clang-common.cmake")
scfa_android_toolchain(x86_64)
include("${CMAKE_CURRENT_LIST_DIR}/android-common.cmake")
# The NDK's file names the compiler, and only the first time that it is read.
scfa_add_compiler_option(C CXX)
