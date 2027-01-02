include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The NDK's own toolchain file, behind the folder and the words that android-clang-common.cmake has chosen for it: its clang,
# bionic and libc++, the last linked statically.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md
include("${SCFA_ANDROID_NDK}/build/cmake/android.toolchain.cmake")
