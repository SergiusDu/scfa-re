# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Runs functions of the commands with made-up programs, which answer as the real ones do on Windows: none starts when
# its command line has more than 32,767 characters. Files are made up too, and exist only in memory. Prints what the
# functions made of the answers; writes no file.
# ProgramTests.cpp runs it: cmake -DCASE=<name of a case below> -P programs-test.cmake
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH SCFA_ROOT)
cmake_path(GET SCFA_ROOT PARENT_PATH SCFA_ROOT)
include("${CMAKE_CURRENT_LIST_DIR}/made-up-programs.cmake")
string(REPEAT "x" 100 long)

# A case that needs the steps of the commands includes cmake/launch/steps.cmake itself, there, and puts
# scfa_preset_folder to the folder that never exists: for a checkout where nothing is built a preset's folder is one
# that never exists; in the real one a case would read what this computer built last.
# https://github.com/Draiget/scfa-re/issues/1219

include("${CMAKE_CURRENT_LIST_DIR}/programs-checkouts.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/programs-cache.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/programs-swap.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/programs-answers.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/programs-builds.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/programs-records.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/wsl-answers.cmake")

# Each file proves its cases in a function that takes the case name; the others do nothing for this CASE.
scfa_test_checkouts("${CASE}")
scfa_test_cache("${CASE}")
scfa_test_swap("${CASE}")
scfa_test_answers("${CASE}")
scfa_test_builds("${CASE}")
scfa_test_records("${CASE}")
scfa_test_records_wsl("${CASE}")
