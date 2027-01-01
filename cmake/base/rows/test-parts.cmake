include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Reads the test membership rows shared by configure and the command line.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests

# Keeps the parts of each folder of tests/ in the global property SCFA_PARTS_OF_TESTS_<folder>, and those of a test that is
# a script in SCFA_PARTS_OF_TEST_<name>.
function(scfa_tests_of)
  cmake_parse_arguments(PARSE_ARGV 0 row "" "" "FOLDERS;NAMES")
  foreach(name IN LISTS row_NAMES)
    set_property(GLOBAL PROPERTY SCFA_PARTS_OF_TEST_${name} ${row_UNPARSED_ARGUMENTS})
  endforeach()
  foreach(folder IN LISTS row_FOLDERS)
    set_property(GLOBAL PROPERTY SCFA_PARTS_OF_TESTS_${folder} ${row_UNPARSED_ARGUMENTS})
  endforeach()
endfunction()

function(scfa_parts_of_test out name)
  get_property(parts GLOBAL PROPERTY SCFA_PARTS_OF_TEST_${name})
  set(${out} "${parts}" PARENT_SCOPE)
endfunction()

function(scfa_parts_of_test_folder out folder)
  get_property(parts GLOBAL PROPERTY SCFA_PARTS_OF_TESTS_${folder})
  set(${out} "${parts}" PARENT_SCOPE)
endfunction()

include("${CMAKE_CURRENT_LIST_DIR}/../../settings/test-parts.cmake")
