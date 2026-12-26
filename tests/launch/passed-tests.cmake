# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# A test that passed is left out until something of it changes, and no other: with the real ctest and
# cmake/launch/passed-tests.cmake, on a project whose tests write down that they ran. ctest runs it as `passed_tests`:
#
#   cmake -DWORK=<a folder of its own> -DNINJA=<ninja> -P tests/launch/passed-tests.cmake
#
# It writes some kB, all of them into WORK.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#only-what-changed
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_path(SET SCFA_ROOT NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..")
include("${SCFA_ROOT}/cmake/launch/steps.cmake")

if(DEFINED ASK)
  scfa_forget_what_changed(count "${ASK}")
  return()
endif()
if("${WORK}" STREQUAL "" OR (EXISTS "${WORK}" AND NOT EXISTS "${WORK}/made-by-passed-tests.cmake"))
  message(FATAL_ERROR "WORK has to name a folder that is not there yet, or one that this script made.")
endif()
file(REMOVE_RECURSE "${WORK}")
file(WRITE "${WORK}/made-by-passed-tests.cmake" "")
cmake_path(GET CMAKE_COMMAND PARENT_PATH bin)
set(build "${WORK}/build")
file(WRITE "${WORK}/program.txt" "1")
file(WRITE "${WORK}/data.txt" "1")
file(WRITE "${WORK}/word.txt" "right")
file(WRITE "${WORK}/texts/one.txt" "1")
file(WRITE "${WORK}/other/one.txt" "1")
file(WRITE "${WORK}/.gitignore" "/build\n/*.*\n")
set(ENV{GIT_CONFIG_GLOBAL} "${WORK}/made-by-passed-tests.cmake") # nothing of the person's own settings
set(ENV{GIT_CONFIG_NOSYSTEM} 1)
scfa_run(WHY "a checkout of its own" COMMAND git init -q "${WORK}")
scfa_run(WHY "a checkout of its own" COMMAND git -C "${WORK}" add texts other)
set(SCFA_ROOT "${WORK}") # scfa_forget_what_changed asks this checkout
file(WRITE "${WORK}/run.cmake" [==[
file(APPEND "${WORK}/ran.txt" "${NAME};")
file(READ "${WORK}/word.txt" word)
if(NAME STREQUAL "fails" AND NOT word STREQUAL "right")
  message(FATAL_ERROR "planted")
elseif(NAME STREQUAL "skips")
  execute_process(COMMAND "${CMAKE_COMMAND}" -E echo "[  SKIPPED ] Planted.Case (0 ms)" COMMAND_ERROR_IS_FATAL ANY)
endif()
]==])
file(CONFIGURE OUTPUT "${WORK}/CMakeLists.txt" @ONLY CONTENT [==[
cmake_minimum_required(VERSION @CMAKE_VERSION@)
project(passed LANGUAGES NONE)
enable_testing()
foreach(name IN ITEMS passes reads opens fails skips each)
  set(files program.txt)
  if(name STREQUAL "reads")
    list(APPEND files data.txt)
  endif()
  add_test(NAME ${name} COMMAND "${CMAKE_COMMAND}" "-DWORK=@WORK@" -DNAME=${name} "-DMORE=${MORE_${name}}" -P "@WORK@/run.cmake"
    BUILD_DEPENDS ${files})
endforeach()
set_tests_properties(each PROPERTIES SCFA_EACH_RUN "it asks for something that no file has")
set_tests_properties(opens PROPERTIES SCFA_READS "texts")
if(NAMELESS)
  add_test(NAME nameless COMMAND "${CMAKE_COMMAND}" -E true)
endif()
]==])

function(configure)
  scfa_run(WHY "a small project with tests" COMMAND "${CMAKE_COMMAND}" -G Ninja "-DCMAKE_MAKE_PROGRAM=${NINJA}" -S "${WORK}" -B "${build}"
    ${ARGN} OUTPUT_QUIET)
endfunction()

# Runs the tests as scfa_try_tests does, and stops when others ran than <...>. <case> says what changed before.
function(expect case)
  file(WRITE "${WORK}/ran.txt" "")
  scfa_forget_what_changed(count "${build}")
  scfa_ask(said WHY "the tests of the small project" ENDS 0 8
    COMMAND "${bin}/ctest" --test-dir "${build}" --out-of-date)
  if(NOT case STREQUAL "broken off")
    scfa_keep_only_passed(ran "${build}")
  endif()
  file(READ "${WORK}/ran.txt" names)
  string(REGEX REPLACE ";$" "" names "${names}")
  list(SORT names)
  set(right ${ARGN})
  list(SORT right)
  list(LENGTH right many)
  if(NOT "${names}" STREQUAL "${right}" OR NOT count EQUAL 6 OR (NOT case STREQUAL "broken off" AND NOT ran EQUAL many))
    message(FATAL_ERROR "${case}: of ${count} tests these ran: ${names}. Right are: ${right}\n${said}")
  endif()
  message("${case}: ${many} of ${count} ran")
endfunction()

# Writes <text> into <file>. ctest compares times, so the file is newer than each stamp.
function(change file text)
  file(WRITE "${WORK}/${file}" "${text}")
endfunction()

set(always skips each)
configure()
scfa_mark(failed "${build}") # a build of the checkout is known by its CMakeCache.txt, this one is not
if(failed)
  message(FATAL_ERROR "The folder ${build} got no mark: ${failed}")
endif()
expect("first run" passes reads opens fails ${always})
expect("nothing changed" ${always})
change(data.txt 2)
expect("a file that one of them reads" reads ${always})
change(texts/one.txt 2)
expect("a file of the checkout that one opens" opens ${always})
change(texts/one.txt 2)
change(other/one.txt 2)
expect("the same text again, and a file that nobody opens" ${always})
change(texts/two.txt 1)
expect("a new file" opens ${always})
change(program.txt 2)
expect("what all are built from" passes reads opens fails ${always})
change(word.txt wrong)
change(program.txt 3)
expect("one fails" passes reads opens fails ${always})
expect("it fails still" fails ${always})
change(word.txt right)
expect("it is cured" fails ${always})
expect("nothing changed again" ${always})
configure(-DMORE_passes=other)
expect("the command of one" passes ${always})
set(ENV{SCFA_PLANTED} 1)
expect("a variable that tests read" passes reads opens fails ${always})
change(data.txt 3)
expect("broken off" reads ${always})
expect("behind one that was broken off" passes reads opens fails ${always})

# ---- One that says not what it is made of, asked by this script in a second process ----
configure(-DNAMELESS=ON)
scfa_ask(said WHY "a test that names no files" ENDS 1
  COMMAND "${CMAKE_COMMAND}" "-DASK=${build}" -P "${CMAKE_CURRENT_LIST_DIR}/passed-tests.cmake" ERROR_VARIABLE wrong)
if(NOT wrong MATCHES "test-inputs: the test nameless")
  message(FATAL_ERROR "a test that says not what it is made of passed: ${said}${wrong}")
endif()
message("a test that names no files is refused")
