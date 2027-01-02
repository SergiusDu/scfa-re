# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/989
#
# What a check on GitHub knew when it failed, for .github/actions/red-job:
#
#   cmake -DBUILD=<folder> [-DLOGS=<folder>] [-DOUT=<folder>] [-DSUMMARY=<file>] [-DAGAIN=<command>] -P cmake/launch/github/failed-job-evidence.cmake
#
# OUT, <BUILD>/red unless said, has the logs of the steps as <step>.txt already: what a build, ctest or a program printed.
# Those of LOGS, <step>.log as `scfa` writes them on GitHub (scfa_try_logged in cmake/launch/steps.cmake), are taken there
# first.
# Beside them it writes
# - tests/<name>.txt: the output of each test that failed, alone and with the command that ran it
# - crashed.txt: the names of those that a signal ended, or no such file
# - machine.txt: what the computer has
# and behind SUMMARY what failed first (cmake/launch/failures.cmake) and how to repeat it.
#
# With -DSTACKS=ON it does only this: it starts each test of crashed.txt once more under gdb, and tests/<name>.stack.txt
# gets the stacks of all threads. A crash that does not come again leaves none.
#
# tests/launch/red-job.cmake runs it on a failed run of ctest.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#failing-first-loud-seen

include("${CMAKE_CURRENT_LIST_DIR}/../../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/glob.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/long-lists.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../failures.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/append-to-step-summary.cmake")

if(NOT BUILD)
  scfa_fault(test-inputs FOUND "BUILD is not set" NEEDED "the folder of the build that failed"
    NEXT "cmake -DBUILD=<folder> -P cmake/launch/github/failed-job-evidence.cmake")
endif()
if(NOT OUT)
  set(OUT "${BUILD}/red")
endif()
set(last "${BUILD}/Testing/Temporary/LastTest.log")

# Sets <out> to what ctest wrote about the test <name>, or to nothing.
function(scfa_red_test out name)
  set(${out} "" PARENT_SCOPE)
  if(NOT EXISTS "${last}")
    return()
  endif()
  file(READ "${last}" log)
  string(FIND "${log}" " Testing: ${name}\n" at)
  if(at LESS 0)
    return()
  endif()
  string(SUBSTRING "${log}" ${at} -1 log)
  string(FIND "${log}" "\nTest time = " end)
  string(SUBSTRING "${log}" 0 ${end} log)
  string(STRIP "${log}" log)
  set(${out} "${log}\n" PARENT_SCOPE)
endfunction()

if(STACKS)
  if(NOT EXISTS "${OUT}/crashed.txt")
    return()
  endif()
  find_program(gdb gdb OPTIONAL)
  if(NOT gdb)
    scfa_instead(WANTED "the stacks of what crashed" TAKEN "the names and the output alone"
      RIGHT_BECAUSE "without gdb nobody can read a stack, and the job is red already")
    return()
  endif()
  file(STRINGS "${OUT}/crashed.txt" names)
  list(SUBLIST names 0 3 names) # each can take its two minutes
  foreach(name IN LISTS names)
    scfa_red_test(text "${name}")
    if(NOT text MATCHES "\nCommand: ([^\n]*)\nDirectory: ([^\n]*)\n")
      continue()
    endif()
    set(folder "${CMAKE_MATCH_2}")
    separate_arguments(command UNIX_COMMAND "${CMAKE_MATCH_1}")
    list(GET command 0 first)
    if(first MATCHES "/scfa_test_end$") # it starts the program that crashed
      list(POP_FRONT command)
    endif()
    scfa_ask(text WHY "the stacks of all threads where ${name} ends"
      EACH_END_BECAUSE "gdb ends as the test does, and what it printed until then is the evidence"
      COMMAND "${gdb}" -batch -ex "set pagination off" -ex run -ex "thread apply all backtrace 60" --args ${command}
      WORKING_DIRECTORY "${folder}" TIMEOUT 120 ERROR_VARIABLE errors)
    string(REPLACE "/" "_" file "${name}")
    scfa_write("${OUT}/tests/${file}.stack.txt" CONTENT "${text}\n${errors}" WHY "it says where the test crashed")
  endforeach()
  return()
endif()

if(LOGS)
  scfa_glob_pattern(pattern "${LOGS}")
  file(GLOB logs "${pattern}/*.log")
  foreach(log IN LISTS logs)
    cmake_path(GET log STEM LAST_ONLY step)
    file(COPY_FILE "${log}" "${OUT}/${step}.txt")
  endforeach()
endif()

scfa_glob_pattern(pattern "${OUT}")
file(GLOB logs "${pattern}/*.txt")
list(REMOVE_ITEM logs "${OUT}/machine.txt" "${OUT}/crashed.txt")

set(failed "")
if(EXISTS "${BUILD}/Testing/Temporary/LastTestsFailed.log")
  file(STRINGS "${BUILD}/Testing/Temporary/LastTestsFailed.log" failed)
  list(TRANSFORM failed REPLACE "^[0-9]+:" "")
endif()
foreach(name IN LISTS failed)
  scfa_red_test(text "${name}")
  if(text)
    string(REPLACE "/" "_" file "${name}")
    scfa_write("${OUT}/tests/${file}.txt" CONTENT "${text}" WHY "one test alone is quicker to read than the whole log")
  endif()
endforeach()

set(crashed "")
foreach(log IN LISTS logs)
  file(STRINGS "${log}" lines REGEX "^ *[0-9]+/[0-9]+ +Test +#[0-9]+: .*(\\*\\*\\*Exception|Subprocess aborted)")
  foreach(line IN LISTS lines)
    if(line MATCHES "Test +#[0-9]+: ([^ ]+) ")
      string(APPEND crashed "${CMAKE_MATCH_1}\n")
    endif()
  endforeach()
endforeach()
if(crashed)
  scfa_write("${OUT}/crashed.txt" CONTENT "${crashed}" WHY "each test of it is started once more under gdb")
endif()

cmake_host_system_information(RESULT machine QUERY PROCESSOR_DESCRIPTION NUMBER_OF_LOGICAL_CORES TOTAL_PHYSICAL_MEMORY
  AVAILABLE_PHYSICAL_MEMORY OS_NAME OS_RELEASE OS_VERSION OS_PLATFORM)
list(POP_FRONT machine processor cores memory free)
list(JOIN machine " " system)
set(disk "")
find_program(df df OPTIONAL)
if(df)
  scfa_ask(disk WHY "how full the disk of the build is" EACH_END_BECAUSE "a build that never began has no folder to ask about"
    COMMAND "${df}" -h "${BUILD}" ERROR_QUIET)
else()
  scfa_instead(WANTED "how full the disk is" TAKEN "the processor, the memory and the system alone"
    RIGHT_BECAUSE "a Windows without the tools of Git has no df, and a full disk is told by the logs too")
endif()
scfa_write("${OUT}/machine.txt"
  CONTENT "${processor}\n${cores} threads, ${memory} MB of memory, ${free} MB of it free at the end\n${system}\n${disk}"
  WHY "a fault can come from too little memory, room or processors")

if(SUMMARY)
  set(text "")
  foreach(log IN LISTS logs)
    file(SIZE "${log}" size)
    if(size EQUAL 0)
      continue()
    endif()
    cmake_path(GET log STEM step)
    # Of the steps the last one that ran has failed, and only what failed is told: a step that went well says nothing.
    file(STRINGS "${log}" bad LIMIT_COUNT 1 REGEX "FAILED|\\*\\*\\*|[Ee]rror|assert|Assert")
    if(NOT bad)
      continue()
    endif()
    scfa_failures(what "${log}")
    string(APPEND text "### What failed: ${step}\n\n````text\n${what}\n````\n\n")
  endforeach()
  if(NOT text)
    set(text "### No log says what failed\n\nIt was a step before the build, or one that compares something behind it: its own lines say why.\n\n")
  endif()
  if(AGAIN)
    if(failed AND AGAIN MATCHES "scfa test ")
      list(JOIN failed "|" names)
      string(APPEND AGAIN " -R '^(${names})$'")
    endif()
    string(APPEND text "On your own computer:\n\n````sh\n${AGAIN}\n````\n")
  endif()
  scfa_append_to_step_summary("${SUMMARY}" "${text}")
endif()
