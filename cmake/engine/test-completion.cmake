include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Builds the launcher that checks that GoogleTest reports its end, including tests of engine objects, and that each skipped case
# has a row in tests/may-skip.tsv.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests

include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/target.cmake")

function(scfa_add_test_completion)
  scfa_target(scfa_test_end KIND EXECUTABLE EXCLUDE_FROM_ALL
    FOR "fails a GoogleTest process that exits before its tests finish, or skips one without a row"
    SOURCES "${PROJECT_SOURCE_DIR}/tools/testwatch/TestEnd.cpp")
  target_include_directories(scfa_test_end PRIVATE "${PROJECT_SOURCE_DIR}/src")
  target_compile_definitions(scfa_test_end PRIVATE
    "SCFA_ALL_SKIPPED=\"scfa_test_end: every test was skipped, as its row allows\""
    "SCFA_MAY_SKIP_FILE=\"${PROJECT_SOURCE_DIR}/tests/may-skip.tsv\"")
  target_link_libraries(scfa_test_end PRIVATE scfa_codegen)
  scfa_ours(scfa_test_end)
  set_target_properties(scfa_test_end PROPERTIES FOLDER "Tests" RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/testwatch")
endfunction()
