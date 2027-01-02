include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# How a test hears of the folders of this computer: while it runs, so that the compiler cache serves each checkout with the
# objects of all others. test.cmake says the words of the rows.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
include("${CMAKE_CURRENT_LIST_DIR}/fault.cmake")

# Writes <path> down as <word>, for tests/checkout/Checkout.h.
function(scfa_path_for_tests word path)
  file(GENERATE OUTPUT "${PROJECT_BINARY_DIR}/paths-for-tests/$<CONFIG>/${word}" CONTENT "${path}")
endfunction()

# The same for a path that is there only with the row <name>, such as a program that the row needs.
function(scfa_test_path name word path)
  _scfa_program_of_test(program "${name}")
  if(NOT program STREQUAL "")
    scfa_path_for_tests("${word}" "${path}")
  endif()
endfunction()

# Stops when one of the defines <...> of the row <name> has a path of the checkout, of the build folder or of a product.
function(_scfa_no_folder_in name)
  foreach(define IN LISTS ARGN)
    foreach(folder IN ITEMS "${PROJECT_SOURCE_DIR}" "${PROJECT_BINARY_DIR}" "$<TARGET_FILE")
      string(FIND "${define}" "${folder}" at)
      if(NOT at EQUAL -1)
        scfa_fault(folder-in-test FOUND "the test ${name} is compiled with ${define}" NEEDED "an object that each checkout can use"
          NEXT "Ask scfa::tests::InCheckout for a path of the checkout, and name it behind READS; \
write another one down with scfa_test_path, and ask scfa::tests::PathFromBuild")
      endif()
    endforeach()
  endforeach()
endfunction()

function(scfa_test_file name)
  cmake_parse_arguments(PARSE_ARGV 1 it "" "FILE" "INCLUDES;DEFINES")
  _scfa_no_folder_in("${name}" ${it_DEFINES})
  _scfa_program_of_test(program "${name}")
  if(program STREQUAL "")
    return()
  endif()
  _scfa_in_checkout(file "${it_FILE}")
  _scfa_in_checkout(includes ${it_INCLUDES})
  set_property(SOURCE "${file}" TARGET_DIRECTORY ${program} APPEND PROPERTY INCLUDE_DIRECTORIES ${includes})
  set_property(SOURCE "${file}" TARGET_DIRECTORY ${program} APPEND PROPERTY COMPILE_DEFINITIONS ${it_DEFINES})
endfunction()
