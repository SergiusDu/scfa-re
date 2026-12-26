include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Which file of a test may know the folders of this computer: one alone, so that the compiler cache serves each checkout with all
# others. test.cmake says the words of the rows.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
include("${CMAKE_CURRENT_LIST_DIR}/fault.cmake")

# Stops when one of the defines <...> of the row <name> has the path of <folder> in it.
function(_scfa_no_folder_in name folder next)
  foreach(define IN LISTS ARGN)
    string(FIND "${define}" "${folder}" at)
    string(FIND "${define}" "$<TARGET_FILE" file)
    if(NOT at EQUAL -1 OR NOT file EQUAL -1)
      scfa_fault(folder-in-test FOUND "the test ${name} is compiled with ${define}" NEEDED "an object that each checkout can use"
        NEXT "${next}")
    endif()
  endforeach()
endfunction()

function(scfa_test_file name)
  cmake_parse_arguments(PARSE_ARGV 1 it "" "FILE" "INCLUDES;DEFINES")
  string(REPLACE "${PROJECT_BINARY_DIR}" "" given "${it_DEFINES}") # it can lie in the checkout
  string(FIND "${given}" "${PROJECT_SOURCE_DIR}" at)
  if(NOT at EQUAL -1)
    scfa_fault(folder-in-test FOUND "scfa_test_file(${name}) hands over a path of the checkout"
      NEEDED "a path that the row names, as the test is left out while nothing has changed that it names"
      NEXT "Ask scfa::tests::InCheckout for it, and name it behind READS in the row")
  endif()
  _scfa_program_of_test(program "${name}")
  if(program STREQUAL "")
    return()
  endif()
  _scfa_in_checkout(file "${it_FILE}")
  _scfa_in_checkout(includes ${it_INCLUDES})
  set_property(SOURCE "${file}" TARGET_DIRECTORY ${program} APPEND PROPERTY INCLUDE_DIRECTORIES ${includes})
  set_property(SOURCE "${file}" TARGET_DIRECTORY ${program} APPEND PROPERTY COMPILE_DEFINITIONS ${it_DEFINES})
endfunction()
