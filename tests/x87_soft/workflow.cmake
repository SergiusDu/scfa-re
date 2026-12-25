include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/262
#
# Runs the tests of .github/workflows/x87-reference.yml with what the compiler read for each object:
#
#   cmake -DX64=<folder> -DARM64=<folder> -P tests/x87_soft/workflow.cmake
#
# <X64> has the program of the tests, which this computer runs, and <ARM64> is the build whose checks are compared with
# Intel's. Both are new: Ninja notes only what it has compiled.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
cmake_path(SET root NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..")
foreach(folder IN ITEMS "${ARM64}" "${X64}")
  cmake_path(ABSOLUTE_PATH folder BASE_DIRECTORY "${root}")
  file(STRINGS "${folder}/CMakeCache.txt" ninja REGEX "^CMAKE_MAKE_PROGRAM:")
  string(REGEX REPLACE "^[^=]*=" "" ninja "${ninja}")
  scfa_run(WHY "notes what the compiler read, for the test of the path filter" COMMAND "${ninja}" -t deps
    WORKING_DIRECTORY "${folder}" OUTPUT_FILE x87-deps.txt)
endforeach()
scfa_run(WHY "the tests of the workflow, with the build whose checks are compared" COMMAND "${CMAKE_COMMAND}" -E env
  "SCFA_X87_CHECKED_BUILD=${ARM64}" "${X64}/scfa_x87_workflow_tests" WORKING_DIRECTORY "${root}")
