include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# `scfa ... with <pull requests>` with the real git on small repositories: a test for each part, as none hangs on another.
# Each writes about 3 MB into its own folder.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/test.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/with/base/pull-request-parts.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/with/base/reads.cmake")

function(_scfa_register_pull_request_part part breaks)
  scfa_with_reads(reads)
  scfa_test_cmake(with_pull_requests_${part} LABEL Launch BREAKS "${breaks}"
    READS ${reads} tests/launch/with docs/development/COMMANDS.md
    COMMAND "-DWORK=${PROJECT_BINARY_DIR}/with-test" ${ARGN})
  # The second is for a part that forgets end_part(), too.
  set_tests_properties(with_pull_requests_${part} PROPERTIES SKIP_REGULAR_EXPRESSION "skipped: "
    FAIL_REGULAR_EXPRESSION "WRONG: ")
endfunction()

function(scfa_register_tests_of_pull_requests)
  _scfa_register_pull_request_part(clean
    "`scfa clean` deletes a trial folder in which somebody works, or `with` does not make a deleted one again"
    -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/with/delete-a-trial-folder.cmake")
  _scfa_register_pull_request_part(ended_files
    "a line that was ended while git wrote files leaves a folder that no line cures"
    -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/with/ended-files.cmake")
  _scfa_register_pull_request_part(ended_notes
    "a line that was ended between two notes of git leaves a folder that no line cures"
    -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/with/ended-notes.cmake")
  _scfa_register_pull_request_part(ended_person "a person's work in a folder that is not whole is deleted"
    -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/with/ended-person.cmake")
  _scfa_register_pull_request_part(folder "the trial folder moves over somebody's changes"
    -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/with/folder.cmake")
  _scfa_register_pull_request_part(guide "a line of the guide about pull requests that are not merged yet does not run"
    -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/with/guide.cmake")
  _scfa_register_pull_request_part(lines "a line with pull requests hands other words to the command behind it"
    -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/with/lines.cmake")
  _scfa_register_pull_request_part(refused "pull requests that conflict, are closed or come from a stranger are built"
    -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/with/refused.cmake")
  scfa_expect_pull_request_parts(ctest delete-a-trial-folder ended-files ended-notes ended-person folder guide lines refused)
endfunction()
