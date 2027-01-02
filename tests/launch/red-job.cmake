# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/989
#
# What a failed job on GitHub keeps (cmake/launch/github/failed-job-evidence.cmake), with the real ctest on three small
# tests, and the table of sizes (cmake/launch/github/client-size-change.cmake). ctest runs it as `red_job`:
#
#   cmake -DWORK=<a folder of its own> -P tests/launch/red-job.cmake
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#failing-first-loud-seen
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")

# Stops when <file> lacks one of the texts behind it.
function(has file)
  if(NOT EXISTS "${file}")
    scfa_fault(program-end FOUND "there is no ${file}" NEEDED "that the script for a failed job writes it"
      NEXT "Look at the scripts in cmake/launch/github")
  endif()
  file(READ "${file}" text)
  foreach(part IN LISTS ARGN)
    string(FIND "${text}" "${part}" at)
    if(at LESS 0)
      scfa_fault(program-end FOUND "${file} does not say \"${part}\":\n${text}" NEEDED "that it says so"
        NEXT "Look at the scripts in cmake/launch/github")
    endif()
  endforeach()
endfunction()

# Stops when <file> has one of the texts behind it.
function(has_not file)
  file(READ "${file}" text)
  foreach(part IN LISTS ARGN)
    string(FIND "${text}" "${part}" at)
    if(NOT at LESS 0)
      scfa_fault(program-end FOUND "${file} says \"${part}\":\n${text}" NEEDED "that only what failed is told there"
        NEXT "Look at cmake/launch/github/failed-job-evidence.cmake")
    endif()
  endforeach()
endfunction()

function(run)
  scfa_run(WHY "try a script of a failed job on small files" COMMAND "${CMAKE_COMMAND}" ${ARGN}
    OUTPUT_VARIABLE text ERROR_VARIABLE text)
endfunction()

# What an earlier run left goes first, so that no evidence of it passes for that of this run.
cmake_path(GET WORK PARENT_PATH around)
scfa_delete("${WORK}" IN "${around}" WHY "evidence of an earlier run would pass for that of this one")
scfa_mark(not_marked "${WORK}")
if(not_marked)
  scfa_fault(file-stays FOUND "${WORK} could not be marked: ${not_marked}" NEEDED "a folder that the next run may delete"
    NEXT "Look whether the folder of the tests can be written to")
endif()

file(MAKE_DIRECTORY "${WORK}/red")
scfa_write("${WORK}/says.cmake" WHY "one test of it passes and one fails, with letters that CMake could take for its own"
  CONTENT "message(NOTICE \"a [word] of \${NAME}; and more\")\nif(NAME STREQUAL bad)\n  message(FATAL_ERROR \"it is 3, not 4\")\nendif()\n")
set(tests "")
foreach(name good bad)
  string(APPEND tests "add_test(${name} \"${CMAKE_COMMAND}\" \"-DNAME=${name}\" -P \"${WORK}/says.cmake\")\n")
endforeach()
find_program(sh sh NO_CMAKE_PATH OPTIONAL)
if(sh AND NOT CMAKE_HOST_WIN32)
  scfa_write("${WORK}/crash.sh" CONTENT "echo before the crash\nkill -SEGV $$\n" WHY "a signal ends this test")
  string(APPEND tests "add_test(crash \"${sh}\" \"${WORK}/crash.sh\")\n")
else()
  scfa_instead(WANTED "a test that a signal ends" TAKEN "the one that passes and the one that fails"
    RIGHT_BECAUSE "Windows has no signals, and nothing here starts a debugger for its exceptions")
endif()
scfa_write("${WORK}/CTestTestfile.cmake" CONTENT "${tests}" WHY "ctest finds the small tests in it")
scfa_ask(ran WHY "what ctest keeps of tests that fail" ENDS 8
  COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${WORK}" --output-on-failure --output-log "${WORK}/red/tests.txt" ERROR_QUIET)
scfa_write("${WORK}/red/build.txt" CONTENT "[1/2] Building CXX object a.o\n[2/2] Linking a\n" WHY "a step that went well")

run("-DBUILD=${WORK}" "-DSUMMARY=${WORK}/summary.md" "-DAGAIN=./scfa test release"
  -P "${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/github/failed-job-evidence.cmake")
has("${WORK}/red/tests/bad.txt" "a [word] of bad; and more" "it is 3, not 4" "Command: ")
has("${WORK}/red/machine.txt" " threads, ")
has("${WORK}/summary.md" "What failed: tests" "FAILED: test bad" "it is 3, not 4" "./scfa test release -R '^(bad")
has_not("${WORK}/summary.md" "of good" "What failed: build")
if(EXISTS "${WORK}/red/tests/good.txt")
  scfa_fault(program-end FOUND "the test that passed has a file among those that failed" NEEDED "a file for each failed test alone"
    NEXT "Look at cmake/launch/github/failed-job-evidence.cmake")
endif()
if(sh AND NOT CMAKE_HOST_WIN32)
  has("${WORK}/red/tests/crash.txt" "before the crash")
  has("${WORK}/red/crashed.txt" "crash\n")
  has_not("${WORK}/red/crashed.txt" "bad") # it said no, and no signal ended it
  run("-DBUILD=${WORK}" -DSTACKS=ON -P "${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/github/failed-job-evidence.cmake")
  find_program(gdb gdb OPTIONAL)
  if(gdb)
    has("${WORK}/red/tests/crash.stack.txt" "#0 ")
  else()
    scfa_instead(WANTED "the stack of the test that crashed" TAKEN "its name and its output"
      RIGHT_BECAUSE "a computer without gdb goes the same way as the job does there")
  endif()
endif()

# A step before any log.
run("-DBUILD=${WORK}/empty" "-DSUMMARY=${WORK}/empty.md" -DAGAIN=again
  -P "${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/github/failed-job-evidence.cmake")
has("${WORK}/empty.md" "No log says what failed" "again")

# The logs that `scfa` keeps on GitHub, in a folder of their own: each step comes along under its whole name, and the page
# tells only of the one that failed, behind what the page said already.
file(MAKE_DIRECTORY "${WORK}/logged/red")
scfa_write("${WORK}/logs/configure.log" CONTENT "-- Configuring done\n" WHY "a step of scfa that went well")
scfa_write("${WORK}/logs/build-1.2.log" CONTENT "[1/2] Building CXX object a.o\nFAILED: a.o\na.cpp:7:1: error: no [such]; thing\n"
  WHY "a step of scfa that failed, with a point in its name")
scfa_write("${WORK}/logs/notes.md" CONTENT "FAILED: no log at all\n" WHY "only what ends with .log is a log")
scfa_write("${WORK}/logged.md" CONTENT "What an earlier line said\n" WHY "the page of a step can have a text already")
run("-DBUILD=${WORK}/logged" "-DLOGS=${WORK}/logs" "-DSUMMARY=${WORK}/logged.md" "-DAGAIN=./scfa build dev"
  -P "${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/github/failed-job-evidence.cmake")
has("${WORK}/logged/red/configure.txt" "Configuring done")
has("${WORK}/logged/red/build-1.2.txt" "a.cpp:7:1: error: no [such]; thing")
has("${WORK}/logged.md" "What an earlier line said\n" "What failed: build-1" "a.cpp:7:1: error: no [such]; thing" "./scfa build dev\n")
has_not("${WORK}/logged.md" "What failed: configure" "no log at all")
if(EXISTS "${WORK}/logged/red/notes.txt")
  scfa_fault(program-end FOUND "a file that is no log was taken for one" NEEDED "that only the files *.log come along"
    NEXT "Look at LOGS in cmake/launch/github/failed-job-evidence.cmake")
endif()

# The sizes: nothing is known before master's first build, then the difference in both directions.
set(kept "${WORK}/size/linux.txt")
string(REPEAT "x" 29999 text) # and the end of the line
scfa_write("${WORK}/client" CONTENT "${text}" WHY "30000 bytes stand for the client")
scfa_write("${WORK}/app" CONTENT "" WHY "one byte stands for the app")
set(measure "-DFILES=${WORK}/client,${WORK}/app" "-DKEPT=${kept}" "-DSUMMARY=${WORK}/size.md")
set(ENV{GITHUB_SHA} 0123456789abcdef)
run(${measure} -P "${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/github/client-size-change.cmake")
has("${WORK}/size.md" "| `client` | 0.03 MB | not known |")
has("${kept}" "0123456789abcdef\nclient 30000\napp 1\n")
scfa_write("${WORK}/client" CONTENT "${text}x${text}" WHY "a client of twice the size")
scfa_delete("${WORK}/app" IN "${WORK}" WHY "the next one has no byte at all")
file(TOUCH "${WORK}/app")
run(${measure} -P "${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/github/client-size-change.cmake")
has("${WORK}/size.md" "Against master (012345678)" "| `client` | 0.06 MB | +0.03 MB, 30000 bytes |" "| `app` | 0.00 MB | -0.00 MB, -1 bytes |")
