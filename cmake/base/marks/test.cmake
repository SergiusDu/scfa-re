include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Declares a test program and its test. It says what breaks when it fails, or is refused.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#marks
#
#   scfa_test(<name> SOURCES <file>... ENGINE none BREAKS "<what a player or developer then has>"
#     [ALONE "<why it needs a process of its own>"] [NEEDS <target or file>...])
#
# The program is scfa_<name>_tests. ENGINE names the kind of engine that the test links; only `none` is there until the
# engine has its archive: https://github.com/Draiget/scfa-re/blob/master/docs/development/build/SIMULATION_AND_RELEASE.md#tests-and-the-engine
#
#   scfa_first_test(<name> BREAKS "<...>" BEFORE <folder>... COMMAND <program> <arg>...)
#
# One that every test of these folders needs: when it fails, none of them runs, also when only one was asked for.
include("${CMAKE_CURRENT_LIST_DIR}/target.cmake")
define_property(TEST PROPERTY SCFA_BREAKS BRIEF_DOCS "What breaks when the test fails")
define_property(TEST PROPERTY SCFA_ALONE BRIEF_DOCS "Why the test has a program of its own")

function(scfa_test name)
  cmake_parse_arguments(PARSE_ARGV 1 it "" "ENGINE;BREAKS;ALONE" "SOURCES;NEEDS")
  scfa_look_at_marks(scfa_test "${name}" it)
  if(NOT it_ENGINE STREQUAL "none")
    scfa_fault(mark-missing FOUND "scfa_test(${name} ... ENGINE ${it_ENGINE}) names an engine that has no archive"
      NEEDED "ENGINE none" NEXT "Declare a test with the engine as its neighbours are, until the archive is there")
  endif()
  set(program scfa_${name}_tests)
  scfa_target(${program} KIND EXECUTABLE FOR "tells when this breaks: ${it_BREAKS}" SOURCES ${it_SOURCES} EXCLUDE_FROM_ALL)
  target_include_directories(${program} PRIVATE "${PROJECT_SOURCE_DIR}/src")
  target_link_libraries(${program} PRIVATE gtest_main)
  set(needs "")
  if(DEFINED it_NEEDS)
    set(needs BUILD_DEPENDS ${it_NEEDS})
  endif()
  add_test(NAME ${name} COMMAND ${program} ${needs})
  set_tests_properties(${name} PROPERTIES SCFA_BREAKS "${it_BREAKS}")
  if(DEFINED it_ALONE)
    set_tests_properties(${name} PROPERTIES SCFA_ALONE "${it_ALONE}")
  endif()
endfunction()

function(scfa_first_test name)
  cmake_parse_arguments(PARSE_ARGV 1 it "" "BREAKS" "BEFORE;COMMAND")
  scfa_look_at_marks(scfa_first_test "${name}" it)
  add_test(NAME ${name} COMMAND ${it_COMMAND} WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
  set_tests_properties(${name} PROPERTIES FIXTURES_SETUP ${name} SCFA_BREAKS "${it_BREAKS}")
  foreach(folder IN LISTS it_BEFORE)
    get_property(tests DIRECTORY "${folder}" PROPERTY TESTS)
    list(REMOVE_ITEM tests ${name})
    if(tests)
      set_property(TEST ${tests} DIRECTORY "${folder}" APPEND PROPERTY FIXTURES_REQUIRED ${name})
    endif()
  endforeach()
endfunction()
