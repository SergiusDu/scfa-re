include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# The check of scfa_math_dump after its build (dump.cmake): the program runs in parts side by side, one for each
# processor and at most eight, and each part takes its share of the targets.
#
#   cmake -DPROGRAM=<scfa_math_dump> -DGOLDEN=<file> -DVALUES=<file> -DLOGS=<folder> -P check-after-build.cmake
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
cmake_host_system_information(RESULT parts QUERY NUMBER_OF_LOGICAL_CORES)
if(parts GREATER 8)
  set(parts 8)
elseif(parts LESS 1)
  set(parts 1)
endif()
math(EXPR last "${parts} - 1")

file(MAKE_DIRECTORY "${LOGS}")
set(commands "")
foreach(index RANGE ${last})
  scfa_write("${LOGS}/part_${index}.txt" CONTENT "" WHY "the log of an earlier check is not read for this one")
  # To a file: execute_process gives what one command prints to the next one, which reads nothing.
  if(index GREATER 0)
    list(APPEND commands COMMAND)
  endif()
  list(APPEND commands "${CMAKE_COMMAND}" -E env GTEST_TOTAL_SHARDS=${parts} GTEST_SHARD_INDEX=${index}
    "${PROGRAM}" --check "${GOLDEN}" --values "${VALUES}" --iters 131072 --log "${LOGS}/part_${index}.txt")
endforeach()
scfa_ask(parts_said WHY "whether the engine's math gives retail's results"
  EACH_END_BECAUSE "the end of each part is looked at below, with its log" COMMAND ${commands})

set(failed "")
set(checked 0)
set(targets "none")
foreach(index RANGE ${last})
  list(GET parts_said_ENDS ${index} result)
  set(log "")
  if(EXISTS "${LOGS}/part_${index}.txt")
    file(READ "${LOGS}/part_${index}.txt" log)
  endif()
  if(NOT result STREQUAL "0")
    string(APPEND failed "${log}\nPart ${index} of ${parts} ended with ${result}.\n")
  elseif(log MATCHES "VARIANT")
    message(STATUS "${log}")
  endif()
  if(log MATCHES "\\): ([0-9]+) of ([0-9]+) targets")
    math(EXPR checked "${checked} + ${CMAKE_MATCH_1}")
    set(targets "${CMAKE_MATCH_2}")
  endif()
endforeach()
if(failed)
  scfa_fault(program-end FOUND "${failed}" NEEDED "retail's results from each target"
    NEXT "Find what changed the engine's math: tools/difffuzz/README.md")
endif()
if(NOT checked STREQUAL targets)
  scfa_fault(program-end FOUND "the parts checked ${checked} targets, and scfa_math_dump has ${targets}"
    NEEDED "each target in one part" NEXT "Read what the parts say: ${LOGS}")
endif()
message(STATUS "scfa_math_dump: all ${targets} targets give retail's results (${parts} parts)")
