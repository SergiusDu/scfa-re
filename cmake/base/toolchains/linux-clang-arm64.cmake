# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Linux ARM64 (aarch64), for the headless simulation, the server and the client: linux-clang-common.cmake says with what.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md
#
#   cmake --preset linux-clang-arm64-release && cmake --build --preset linux-clang-arm64-release

include("${CMAKE_CURRENT_LIST_DIR}/../least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/linux-clang-common.cmake")
scfa_linux_toolchain(arm64)
