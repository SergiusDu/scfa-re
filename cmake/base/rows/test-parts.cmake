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

# Sets <out> to the parts whose tests are C++ programs of one build. tools has others beside them
# (cmake/launch/commands/test.cmake).
function(scfa_cpp_parts out)
  set(${out} game server headless editor tools PARENT_SCOPE)
endfunction()

# Sets <out> to the parts that the test program <name> belongs to: those of each folder of tests/ that its sources <...>,
# paths from the project's root, lie in, whatever their order. One without a source there stands in the table by its own
# name. <homeless> gets the folders, or the name, that no row has.
function(scfa_parts_of_program out homeless name)
  set(homes "")
  foreach(source IN LISTS ARGN)
    if(source MATCHES "^tests/([^/]+)/")
      list(APPEND homes "${CMAKE_MATCH_1}")
    endif()
  endforeach()
  if(NOT homes)
    set(homes "${name}")
  endif()
  list(REMOVE_DUPLICATES homes)
  scfa_cpp_parts(cpp_parts)
  set(of "")
  set(none "")
  foreach(home IN LISTS homes)
    scfa_parts_of_test_folder(parts "${home}")
    if(NOT parts)
      list(APPEND none "${home}")
    endif()
    list(APPEND of ${parts})
  endforeach()
  set(unknown "${of}")
  list(REMOVE_ITEM unknown ${cpp_parts})
  if(unknown)
    scfa_fault(test-part FOUND "tests/ folders of ${name} belong to \"${unknown}\", which has no C++ tests"
      NEEDED "one of the parts that have some: ${cpp_parts}" NEXT "Correct the row in cmake/settings/test-parts.cmake")
  endif()
  set(in_order "") # as the parts have them, so that the order of the sources shows nowhere
  foreach(part IN LISTS cpp_parts)
    if(part IN_LIST of)
      list(APPEND in_order "${part}")
    endif()
  endforeach()
  set(${out} "${in_order}" PARENT_SCOPE)
  set(${homeless} "${none}" PARENT_SCOPE)
endfunction()

include("${CMAKE_CURRENT_LIST_DIR}/../marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../settings/test-parts.cmake")
