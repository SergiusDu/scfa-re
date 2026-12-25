# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The record of a test run has each test of it and no other, also when a test asks ctest about the same build folder or
# builds there meanwhile, when another run has half written what it measured, and after a run that was broken off. With the
# real CMake and ctest and the files of cmake/base/record, on a project of four tests that do nothing. ctest runs it as
# `record`:
#
#   cmake -DWORK=<a folder of its own> -DNINJA=<ninja> -P tests/launch/record.cmake
#
# It writes some kB, all of them into WORK.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#record
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)

cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH SOURCE)
cmake_path(GET SOURCE PARENT_PATH SOURCE)
if("${WORK}" STREQUAL "" OR (EXISTS "${WORK}" AND NOT EXISTS "${WORK}/made-by-record.cmake"))
  message(FATAL_ERROR "WORK has to name a folder that is not there yet, or one that this script made.")
endif()
file(REMOVE_RECURSE "${WORK}")
file(WRITE "${WORK}/made-by-record.cmake" "")
cmake_path(GET CMAKE_COMMAND PARENT_PATH bin)
file(CONFIGURE OUTPUT "${WORK}/source/CMakeLists.txt" @ONLY CONTENT [==[
cmake_minimum_required(VERSION @CMAKE_VERSION@)
project(record LANGUAGES NONE)
enable_testing()
include([[@SOURCE@/cmake/base/record/record.cmake]])
scfa_record()
add_custom_target(nothing ALL COMMAND "${CMAKE_COMMAND}" -E true)
add_test(NAME first COMMAND "${CMAKE_COMMAND}" -E true)
add_test(NAME asks COMMAND [[@bin@/ctest]] --test-dir "${PROJECT_BINARY_DIR}" -N)
add_test(NAME asks_again COMMAND [[@bin@/ctest]] --test-dir "${PROJECT_BINARY_DIR}" --show-only=json-v1)
add_test(NAME builds COMMAND "${CMAKE_COMMAND}" --build "${PROJECT_BINARY_DIR}")
set_tests_properties(asks PROPERTIES DEPENDS first PASS_REGULAR_EXPRESSION "Total Tests: [45]")
set_tests_properties(asks_again PROPERTIES DEPENDS asks)
set_tests_properties(builds PROPERTIES DEPENDS asks_again)
if(BESIDE STREQUAL "half") # after the questions, whose ctest deletes it. A link to nothing is listed and cannot be read.
  set(half "${PROJECT_BINARY_DIR}/.cmake/instrumentation/v1/data/ctest-4567-2026-01-01T00-00-00-0000.json.tmp89abc")
  if(CMAKE_HOST_WIN32) # a link there needs a right of its own
    add_test(NAME writes COMMAND "${CMAKE_COMMAND}" -E touch "${half}")
  else()
    add_test(NAME writes COMMAND "${CMAKE_COMMAND}" -E create_symlink nothing "${half}")
  endif()
  set_tests_properties(writes PROPERTIES DEPENDS builds)
endif()
]==])

# Runs the tests of a new build folder and sets <out> to its record. <beside> says what else lies there: `half`, two
# measurements that another run is still writing, `old`, one of a test run that was broken off, or `nothing`.
function(run out beside)
  set(build "${WORK}/${beside}")
  execute_process(COMMAND "${CMAKE_COMMAND}" -G Ninja "-DCMAKE_MAKE_PROGRAM=${NINJA}" -S "${WORK}/source" -B "${build}"
    "-DBESIDE=${beside}" OUTPUT_QUIET COMMAND_ERROR_IS_FATAL ANY)
  set(data "${build}/.cmake/instrumentation/v1/data")
  if(beside STREQUAL "half")
    file(WRITE "${data}/test-0123-2026-01-01T00-00-00-0000.json" "{ \"role\" : \"te")
  elseif(beside STREQUAL "old")
    file(WRITE "${data}/test-0123-2026-01-01T00-00-00-0000.json"
      "{ \"role\" : \"test\", \"testName\" : \"before\", \"timeStart\" : 1767225600000, \"duration\" : 9 }")
  endif()
  execute_process(COMMAND "${bin}/ctest" --test-dir "${build}" --output-on-failure
    RESULT_VARIABLE status OUTPUT_VARIABLE text ERROR_VARIABLE text)
  if(NOT status EQUAL 0)
    message(FATAL_ERROR "ctest ended with ${status}:\n${text}")
  endif()
  set(page "no record\n${text}")
  if(EXISTS "${build}/record/last.md")
    file(READ "${build}/record/last.md" page)
  endif()
  set(${out} "${page}" PARENT_SCOPE)
endfunction()

# Stops when <text> does not match <wanted>.
function(expect what text wanted)
  if(NOT text MATCHES "${wanted}")
    message(FATAL_ERROR "${what}: no \"${wanted}\" in\n${text}")
  endif()
  message("holds: ${what}")
endfunction()

run(page nothing)
expect("a question and a build during the run take nothing out of its record" "${page}" "[|] Tests [|] 4 [|]")
if(page MATCHES "Not (whole|counted)")
  message(FATAL_ERROR "the record tells of another run, and there was none:\n${page}")
endif()
run(page half)
expect("what another run has half written stops nothing" "${page}" "[|] Tests [|] 5 [|]")
expect("and the record says that it lacks something" "${page}" "Not whole:[^\n]* and 2 of its")
run(page old)
expect("a test of a run that was broken off is not counted" "${page}" "[|] Tests [|] 4 [|]")
expect("and the record says so" "${page}" "Not counted: 1 tests")
