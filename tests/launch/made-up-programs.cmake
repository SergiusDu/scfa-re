include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# The made-up programs that programs-test.cmake and windows.cmake run the commands against: the same base files,
# SCFA_ROOT, and execute_process replaced by one that answers through answer(text status <program>), which each
# runner's case defines, and refuses a command line of 32,767 characters or more, as none starts then. Files are
# made up too, and exist only in memory; nothing here writes a file. The runner includes least.cmake before this file.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/text/matched.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/launcher.cmake")
cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH SCFA_ROOT)
cmake_path(GET SCFA_ROOT PARENT_PATH SCFA_ROOT)
include("${SCFA_ROOT}/cmake/cache/cache.cmake")
include("${SCFA_ROOT}/cmake/launch/disk.cmake")
include("${SCFA_ROOT}/cmake/base/run/environment.cmake")
# Sets each name that the test did not give with -D to "".
function(scfa_given)
  foreach(name IN LISTS ARGN)
    if(NOT DEFINED ${name})
      set(${name} "" PARENT_SCOPE)
    endif()
  endforeach()
endfunction()
# CMake keeps its own command as _execute_process.
function(execute_process)
  cmake_parse_arguments(PARSE_ARGV 0 run "ERROR_QUIET;OUTPUT_QUIET;OUTPUT_STRIP_TRAILING_WHITESPACE;ERROR_STRIP_TRAILING_WHITESPACE"
    "WORKING_DIRECTORY;RESULT_VARIABLE;RESULTS_VARIABLE;OUTPUT_VARIABLE;ERROR_VARIABLE;ENCODING" "COMMAND")
  list(JOIN run_COMMAND "   " line) # with two quotes for each word
  string(LENGTH "${line}" length)
  set(status "The filename or extension is too long")
  set(text "")
  if(length LESS 32767)
    set(status 0)
    answer(text status ${run_COMMAND})
  endif()
  if(run_RESULT_VARIABLE)
    set(${run_RESULT_VARIABLE} "${status}" PARENT_SCOPE)
  endif()
  if(run_RESULTS_VARIABLE)
    set(${run_RESULTS_VARIABLE} "${status}" PARENT_SCOPE)
  endif()
  if(run_ERROR_VARIABLE)
    get_property(problem GLOBAL PROPERTY problem) # what the program says as an error
    set(${run_ERROR_VARIABLE} "${problem}" PARENT_SCOPE)
  endif()
  if(run_OUTPUT_VARIABLE)
    set(${run_OUTPUT_VARIABLE} "${text}" PARENT_SCOPE)
  endif()
endfunction()
string(REPEAT "x" 100 long)
