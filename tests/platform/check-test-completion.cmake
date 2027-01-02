# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Checks that CTest watches every GoogleTest program reach completion.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

# Each GoogleTest program is started by the one that sees whether it reached its end (tools/testwatch/TestEnd.cpp), in the
# files that ctest reads. ctest runs it as `test_ends`:
#
#   cmake -DBUILD=<a configured build folder> -DWORK=<a folder of its own> -P tests/platform/check-test-completion.cmake
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")

# Sets <out> to the tests below <folder> that start one of <programs> by themselves, and adds to <count> those that don't.
function(started_alone out count folder programs)
  set(alone "")
  file(STRINGS "${folder}/CTestTestfile.cmake" lines REGEX "^(add_test|subdirs)\\(")
  foreach(line IN LISTS lines)
    if(line MATCHES "^add_test\\(([^ ]+) +\"([^\"]+)\"( +\"([^\"]+)\")?")
      set(test "${CMAKE_MATCH_1}")
      set(second "${CMAKE_MATCH_4}")
      cmake_path(GET CMAKE_MATCH_2 STEM LAST_ONLY first)
      cmake_path(GET second STEM LAST_ONLY second)
      if(first IN_LIST programs)
        list(APPEND alone "${test}")
      elseif(first STREQUAL "scfa_test_end" AND second IN_LIST programs)
        math(EXPR ${count} "${${count}} + 1")
      endif()
    elseif(line MATCHES "^subdirs\\(\"?([^\")]+)")
      cmake_path(ABSOLUTE_PATH CMAKE_MATCH_1 BASE_DIRECTORY "${folder}" OUTPUT_VARIABLE below)
      if(EXISTS "${below}/CTestTestfile.cmake")
        started_alone(more ${count} "${below}" "${programs}")
        list(APPEND alone ${more})
      endif()
    endif()
  endforeach()
  set(${out} "${alone}" PARENT_SCOPE)
  set(${count} "${${count}}" PARENT_SCOPE)
endfunction()

# One that is registered without it is found, in a folder below, too.
scfa_write("${WORK}/CTestTestfile.cmake" WHY "prove the completion check recognizes test launch forms" CONTENT
  "add_test([=[good]=] \"/b/scfa_test_end\" \"/b/one_tests\" \"--x\")\nadd_test(other \"/b/python\" \"/b/one_tests\")\nsubdirs(\"below\")\n")
scfa_write("${WORK}/below/CTestTestfile.cmake" WHY "plant a nested test that exits unchecked" CONTENT "add_test([=[bad]=] \"/b/two_tests.exe\")\n")
set(guarded 0)
started_alone(alone guarded "${WORK}" "one_tests;two_tests")
if(NOT alone STREQUAL "[=[bad]=]" OR NOT guarded EQUAL 1)
  scfa_fault(test-inputs FOUND "The three planted tests gave ${alone} and ${guarded}"
    NEEDED "one unwrapped test and one checked GoogleTest launch" NEXT "Check the completion guard fixture")
endif()

file(STRINGS "${BUILD}/gtest-programs.txt" programs)
load_cache("${BUILD}" READ_WITH_PREFIX THE_ CMAKE_CROSSCOMPILING_EMULATOR)
if(THE_CMAKE_CROSSCOMPILING_EMULATOR)
  return()
endif()
set(guarded 0)
started_alone(alone guarded "${BUILD}" "${programs}")
if(alone OR guarded EQUAL 0)
  list(JOIN alone ", " alone)
  scfa_fault(test-inputs FOUND "CTest starts a GoogleTest program by itself: ${alone} (${guarded} checked)"
    NEEDED "each GoogleTest starts through its completion check" NEXT "Pass the CMake target name to add_test")
endif()
message("${guarded} tests start their program through scfa_test_end")
