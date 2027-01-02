# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# The tests of architecture-guard (tools/architecture-guard), a project of their own like the program: they need
# GoogleTest, which the configure fetches, and no other part of the game.
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
# https://github.com/Draiget/scfa-re/blob/master/docs/development/architecture-guard/README.md#what-holds-the-checker-itself

include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION})
project(scfa_architecture_guard_tests LANGUAGES CXX)
enable_testing()
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/platform.cmake")
scfa_platform()
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/test.cmake")

# Fetches GoogleTest and nothing else, as these tests need no other part of the game.
function(scfa_architecture_guard_fetch_googletest)
  set(SCFA_DEPENDENCIES_ONLY googletest)
  include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../cmake/deps/dependencies.cmake")
endfunction()
scfa_architecture_guard_fetch_googletest()
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../cmake/deps/googletest" "${PROJECT_BINARY_DIR}/googletest-build")
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../tools/architecture-guard" "${PROJECT_BINARY_DIR}/program")

# scfa_architecture_guard_test_files(<folder>)
#
# Sets TESTS to the files with tests in and below <folder>, and NO_TESTS to code there that is named otherwise. Nobody
# would compile it, and its cases would look as if they ran.
function(scfa_architecture_guard_test_files folder)
  scfa_architecture_guard_code("${folder}" BELOW)
  set(others "${SOURCES}")
  list(FILTER SOURCES INCLUDE REGEX "Tests\\.cpp$")
  list(FILTER others EXCLUDE REGEX "Tests\\.cpp$")
  set(TESTS "${SOURCES}" PARENT_SCOPE)
  set(NO_TESTS "${others}" PARENT_SCOPE)
endfunction()

add_subdirectory(calls-by-hand)
add_subdirectory(parts-in-the-build)

# Builds the tests of the guard and registers them: a program without a case, or a filter that names none, fails.
function(scfa_architecture_guard_tests_build)
  scfa_architecture_guard_test_files("${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
  if(NO_TESTS)
    scfa_fault(test-inputs FOUND "Nobody compiles these. Name each <what it tests>Tests.cpp: ${NO_TESTS}"
      NEEDED "each file of the tests compiled, or named as a test by its ending"
      NEXT "Name each <what it tests>Tests.cpp")
  endif()
  get_property(links GLOBAL PROPERTY SCFA_ARCHITECTURE_GUARD_LINKS)
  get_property(permitted GLOBAL PROPERTY SCFA_ARCHITECTURE_GUARD_PERMITTED)
  # These tests have no engine of the game: their engine is the program they test, in the objects of its parts.
  scfa_support_for_tests()
  scfa_engine_for_tests(none architecture_guard_parts_of_program)
  cmake_path(SET root NORMALIZE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../..")
  scfa_test(architecture-guard PROGRAM scfa_architecture_guard_tests ENGINE none
    BREAKS "the checker lets a fault of a module through, or the test program runs no case at all"
    SOURCES ${TESTS} INCLUDES . NEEDS ${links} ${permitted}
    ARGUMENTS --gtest_fail_if_no_test_linked --gtest_fail_if_no_test_selected
    READS .)
  target_compile_definitions(scfa_architecture_guard_tests PRIVATE
    ARCHITECTURE_GUARD_PROJECT="${root}"
    ARCHITECTURE_GUARD_LINKS="${PROJECT_BINARY_DIR}/links.txt"
    ARCHITECTURE_GUARD_PLANTED_LINK="${PROJECT_BINARY_DIR}/planted-link.txt")
  scfa_test_again(architecture-guard-no-case OF architecture-guard
    BREAKS "a test program without a case passes for one that ran"
    ARGUMENTS --gtest_fail_if_no_test_linked --gtest_fail_if_no_test_selected --gtest_filter=NoSuch.*)
  set_tests_properties(architecture-guard-no-case PROPERTIES WILL_FAIL TRUE)
endfunction()
scfa_architecture_guard_tests_build()
