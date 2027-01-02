include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Passes the workflow test's batches of words through the launcher without dispatching any command.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
cmake_path(SET SCFA_ROOT NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..")
set(SCFA_COMMAND scfa)
include("${SCFA_ROOT}/cmake/launch/steps.cmake")
include("${SCFA_ROOT}/cmake/launch/line.cmake")

set(at 4)
while(at LESS CMAKE_ARGC)
  set(count "${CMAKE_ARGV${at}}")
  math(EXPR at "${at} + 1")
  math(EXPR end "${at} + ${count}")
  if(NOT count MATCHES "^[1-9][0-9]*$" OR end GREATER CMAKE_ARGC)
    scfa_fault(workflow-test-arguments FOUND "an incomplete command"
      NEEDED "the number of words followed by that many arguments" NEXT "Check the workflow test's argument batch")
  endif()
  set(line "")
  while(at LESS end)
    scfa_pack(word "${CMAKE_ARGV${at}}")
    list(APPEND line "${word}")
    math(EXPR at "${at} + 1")
  endwhile()
  scfa_read_line(command arguments handed output ${line})
  if(NOT command STREQUAL "help" AND NOT EXISTS "${SCFA_ROOT}/cmake/launch/commands/${command}.cmake")
    scfa_refuse("${command}" "Unknown workflow command ${command}")
  endif()
  if(command STREQUAL "benchmark")
    include("${SCFA_ROOT}/cmake/launch/benchmark/command-arguments.cmake")
    _scfa_benchmark_words(workflow_benchmark ${arguments})
  endif()
endwhile()
