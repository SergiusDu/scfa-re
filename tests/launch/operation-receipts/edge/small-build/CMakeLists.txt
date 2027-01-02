# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# A small build with a compile, a link, a test, a generated file and its reader. Each can be told to make nothing or a
# wrong thing, and each leaves a mark when it starts.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/receipt-of-each-operation.md
include("${SCFA_ROOT}/cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION})
project(OperationReceiptEdge LANGUAGES C)
include("${CMAKE_CURRENT_LIST_DIR}/small-build-targets.cmake")

enable_testing()
scfa_add_trial_instrumentation()
scfa_add_trial_program()
scfa_add_trial_file()
