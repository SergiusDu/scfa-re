# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The record of a test run has each test of it and no other, also when a test asks ctest about the same build folder or
# builds there meanwhile, when another test run goes on in the same folder or has half written what it measured, and after
# a run that was broken off. What another run took all the same is told. With the
# real CMake and ctest and the files of cmake/base/record, on a project of four tests that do nothing. ctest runs it as
# `record`:
#
#   cmake -DWORK=<a folder of its own> -DNINJA=<ninja> -P tests/launch/record.cmake
#
# It writes some kB, all of them into WORK.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#record
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")

cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH SOURCE)
cmake_path(GET SOURCE PARENT_PATH SOURCE)
if("${WORK}" STREQUAL "" OR (EXISTS "${WORK}" AND NOT EXISTS "${WORK}/made-by-record.cmake"))
  scfa_fault(file-stays FOUND "WORK is \"${WORK}\", with files that this script has not made"
    NEEDED "a folder that is not there yet, or one of an earlier run" NEXT "Name another folder with -DWORK")
endif()
file(REMOVE_RECURSE "${WORK}")
scfa_write("${WORK}/made-by-record.cmake" CONTENT "" WHY "the next run knows that it may delete this folder")
cmake_path(GET CMAKE_COMMAND PARENT_PATH bin)
string(CONFIGURE [==[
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
set_tests_properties(asks PROPERTIES DEPENDS first PASS_REGULAR_EXPRESSION "Total Tests: [4-7]")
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
elseif(BESIDE STREQUAL "run") # a second run of ctest during the first, with a test that the first one starts too
  add_test(NAME inner COMMAND "${CMAKE_COMMAND}" -E true)
  add_test(NAME runs COMMAND [[@bin@/ctest]] --test-dir "${PROJECT_BINARY_DIR}" -R "^inner$")
  add_test(NAME keeps COMMAND "${CMAKE_COMMAND}" -E copy "${PROJECT_BINARY_DIR}/record/last.md" "${PROJECT_BINARY_DIR}/inner.md")
  set_tests_properties(runs PROPERTIES DEPENDS builds)
  set_tests_properties(keeps PROPERTIES DEPENDS runs)
  set_tests_properties(inner PROPERTIES DEPENDS keeps)
elseif(BESIDE STREQUAL "taken") # what a run of ctest without this file does: it deletes the times of the four tests
  file(WRITE "${PROJECT_BINARY_DIR}/takes.cmake" "file(GLOB times .cmake/instrumentation/v1/data/*test-*.json)\n"
    "file(REMOVE \${times})\n")
  add_test(NAME takes COMMAND "${CMAKE_COMMAND}" -P takes.cmake WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")
  set_tests_properties(takes PROPERTIES DEPENDS builds)
endif()
]==] project @ONLY)
scfa_write("${WORK}/source/CMakeLists.txt" CONTENT "${project}" WHY "the project whose tests are recorded")

# Runs the tests of a new build folder and sets <out> to its record. <beside> says what else lies there: `half`, two
# measurements that another run is still writing, `old`, one of a test run that was broken off, or `nothing`; `run` and
# `taken` say what a test of the run does.
function(run out beside)
  set(build "${WORK}/${beside}")
  scfa_run(WHY "a build folder with these tests"
    COMMAND "${CMAKE_COMMAND}" -G Ninja "-DCMAKE_MAKE_PROGRAM=${NINJA}" -S "${WORK}/source" -B "${build}"
      "-DBESIDE=${beside}" OUTPUT_QUIET)
  set(data "${build}/.cmake/instrumentation/v1/data")
  if(beside STREQUAL "half")
    scfa_write("${data}/test-0123-2026-01-01T00-00-00-0000.json" CONTENT "{ \"role\" : \"te"
      WHY "another run has written half of it")
  elseif(beside STREQUAL "old")
    scfa_write("${data}/test-0123-2026-01-01T00-00-00-0000.json"
      CONTENT "{ \"role\" : \"test\", \"testName\" : \"before\", \"timeStart\" : 1767225600000, \"duration\" : 9 }"
      WHY "a run that was broken off has left it")
  endif()
  again(page ${beside})
  set(${out} "${page}" PARENT_SCOPE)
endfunction()

# Runs the tests of the build folder <beside> once more and sets <out> to the record.
function(again out beside)
  set(build "${WORK}/${beside}")
  scfa_ask(text WHY "the run of tests whose record is read" ENDS 0 COMMAND "${bin}/ctest" --test-dir "${build}" --output-on-failure)
  set(page "no record\n${text}")
  if(EXISTS "${build}/record/last.md")
    file(READ "${build}/record/last.md" page)
  endif()
  set(${out} "${page}" PARENT_SCOPE)
endfunction()

# Stops when <text> does not match <wanted>.
function(expect what text wanted)
  if(NOT text MATCHES "${wanted}")
    scfa_fault(test-inputs FOUND "${what}: no \"${wanted}\" in\n${text}" NEEDED "a record that says it"
      NEXT "Look at cmake/base/record, which writes the record")
  endif()
  message("holds: ${what}")
endfunction()

run(page nothing)
expect("a question and a build during the run take nothing out of its record" "${page}" "[|] Tests [|] 4 [|]")
if(page MATCHES "Not (whole|counted)")
  scfa_fault(test-inputs FOUND "the record tells of another run, and there was none:\n${page}"
    NEEDED "a record of this run alone" NEXT "Look at cmake/base/record, which writes the record")
endif()
run(page half)
expect("what another run has half written stops nothing" "${page}" "[|] Tests [|] 5 [|]")
expect("and the record says that it lacks something" "${page}" "Not whole:[^\n]* and 2 of its")
run(page old)
expect("a test of a run that was broken off is not counted" "${page}" "[|] Tests [|] 4 [|]")
expect("and the record says so" "${page}" "Not counted: 1 tests")
again(page old) # it is handed on once, for a run that may go on still
again(page old)
if(page MATCHES "Not (whole|counted)")
  scfa_fault(test-inputs FOUND "a run that was broken off is told of for ever:\n${page}"
    NEEDED "a record of this run alone" NEXT "Look at cmake/base/record, which writes the record")
endif()
message("holds: and no later record speaks of it")
run(page run)
expect("a second run in the same folder takes no test out of the record of the first" "${page}" "[|] Tests [|] 7 [|]")
if(page MATCHES "Not (whole|counted)")
  scfa_fault(test-inputs FOUND "the first run has all of its tests, and its record says otherwise:\n${page}"
    NEEDED "a record of this run alone" NEXT "Look at cmake/base/record, which writes the record")
endif()
file(READ "${WORK}/run/inner.md" page)
expect("and the second counts its own test alone" "${page}" "[|] Tests [|] 1 [|]")
expect("and says that there were others" "${page}" "Not counted: 4 tests of another run")
run(page taken)
expect("tests whose times are gone are told" "${page}" "Not whole:[^\n]* times of 4 tests")
