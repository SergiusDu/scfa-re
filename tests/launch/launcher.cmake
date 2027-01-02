# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What cmake/launch/scfa.cmake sets before a command runs: the test scripts that run parts of commands include it, so that
# a part reads the same names as in a real line. A test sets what it looks at to its own value afterwards.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#old-ways
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
set(SCFA_COMMAND scfa)
set(SCFA_COMMAND_ALONE scfa)
set(SCFA_COMMAND_LINE "scfa test")
set(SCFA_HANDED_ON "")
