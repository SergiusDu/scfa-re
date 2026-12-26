include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Cases of a test program that have a test of their own: LEAVES in the row (test.cmake), and here. The row runs
# all others, and a left case that no test takes stops the configure, as nobody would run it any more.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
include("${CMAKE_CURRENT_LIST_DIR}/fault.cmake")

# Sets <out> to the argument by which the test of the row <row> leaves the cases <...> out, or to "" without a case.
function(scfa_leave_cases out row)
  set(argument "")
  if(ARGN)
    list(JOIN ARGN ":" cases)
    set(argument "--gtest_filter=-${cases}")
    set_property(GLOBAL PROPERTY "SCFA_CASES_OF_${row}" "${ARGN}")
    set_property(GLOBAL PROPERTY "SCFA_CASES_LEFT_${row}" "${ARGN}")
    set_property(GLOBAL APPEND PROPERTY SCFA_ROWS_THAT_LEAVE "${row}")
  endif()
  set(${out} "${argument}" PARENT_SCOPE)
endfunction()

# One more test of the program of the row OF, which runs the CASES that this row leaves; `left` alone is all of them. The other
# words are those of scfa_test_again.
function(scfa_test_cases name)
  cmake_parse_arguments(PARSE_ARGV 1 it "" "OF;BREAKS" "CASES")
  # What stands behind CASES can be a word of scfa_test_again as well.
  cmake_parse_arguments(more "RUNS_ONLY_HERE" "LABEL;EACH_RUN;BREAKS;OF" "CASES;ENVIRONMENT" ${ARGN})
  set(it_CASES ${more_CASES})
  scfa_look_at_marks(scfa_test_cases "${name}" it)
  _scfa_program_of_test(program "${it_OF}")
  if(program STREQUAL "")
    return() # the row is not for this build
  endif()
  get_property(all GLOBAL PROPERTY "SCFA_CASES_OF_${it_OF}")
  get_property(left GLOBAL PROPERTY "SCFA_CASES_LEFT_${it_OF}")
  set(cases ${it_CASES})
  if("${cases}" STREQUAL "left")
    set(cases ${all})
  endif()
  foreach(case IN LISTS cases)
    if(NOT case IN_LIST all)
      scfa_fault(mark-missing FOUND "scfa_test_cases(${name} ... CASES ${case}) takes a case that the row ${it_OF} runs itself"
        NEEDED "a case behind LEAVES in that row" NEXT "Add it there, else it runs twice")
    endif()
  endforeach()
  list(REMOVE_ITEM left ${cases})
  set_property(GLOBAL PROPERTY "SCFA_CASES_LEFT_${it_OF}" "${left}")
  list(JOIN cases ":" cases)
  set(words "")
  foreach(word IN ITEMS LABEL EACH_RUN)
    if(DEFINED more_${word})
      list(APPEND words ${word} "${more_${word}}")
    endif()
  endforeach()
  if(more_RUNS_ONLY_HERE)
    list(APPEND words RUNS_ONLY_HERE)
  endif()
  if(DEFINED more_ENVIRONMENT)
    list(APPEND words ENVIRONMENT ${more_ENVIRONMENT})
  endif()
  scfa_test_again("${name}" OF "${it_OF}" BREAKS "${it_BREAKS}" ${words} ARGUMENTS "--gtest_filter=${cases}")
endfunction()

# Behind all rows: stops at a case that a row leaves and no test takes.
function(scfa_look_at_left_cases)
  get_property(rows GLOBAL PROPERTY SCFA_ROWS_THAT_LEAVE)
  foreach(row IN LISTS rows)
    get_property(left GLOBAL PROPERTY "SCFA_CASES_LEFT_${row}")
    if(left)
      list(JOIN left ", " left)
      scfa_fault(mark-missing FOUND "the row ${row} LEAVES ${left}, and no scfa_test_cases takes it"
        NEEDED "a test for each case" NEXT "Say scfa_test_cases(<name> OF ${row} CASES <case> ...), or leave it in the row")
    endif()
  endforeach()
endfunction()
