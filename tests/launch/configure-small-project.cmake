# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Configures the small project of a C++ test with the tools of the build that runs the test, and prints what CMake says:
#
#   cmake -DBUILD=<a configured build folder> -DPROJECT=<its folder> -DMADE=<its build folder>
#         -P tests/launch/configure-small-project.cmake
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/parent-build-tools.cmake")

scfa_parent_build_tools(tools "${BUILD}")
scfa_ask(said WHY "configures the small project of a test" ENDS 0
  COMMAND "${CMAKE_COMMAND}" -G Ninja ${tools} -S "${PROJECT}" -B "${MADE}")
message(NOTICE "${said}")
