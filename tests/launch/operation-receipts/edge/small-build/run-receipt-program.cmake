# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Runs the program of the small build in WORK, where it marks its start.
#
#   cmake -DSCFA_ROOT=<checkout> -DPROGRAM=<program> -DWORK=<build folder> -P run-receipt-program.cmake
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/receipt-of-each-operation.md
include("${SCFA_ROOT}/cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${SCFA_ROOT}/cmake/base/run/run.cmake")

scfa_run(WHY "asks the small program for its answer" COMMAND "${PROGRAM}" WORKING_DIRECTORY "${WORK}")
