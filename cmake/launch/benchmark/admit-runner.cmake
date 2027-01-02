include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Check the benchmark runner's scratch location before preparing either side.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#states-and-events
include("${CMAKE_CURRENT_LIST_DIR}/../../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/run/environment.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/admission-result.cmake")

function(scfa_benchmark_admit_runner out workspace available_blocks)
  set(phase P3)
  set(fault_count 0)
  set(faults "")
  if(NOT IS_DIRECTORY "${workspace}" OR NOT IS_WRITABLE "${workspace}")
    if(workspace STREQUAL "")
      set(workspace GITHUB_WORKSPACE)
    endif()
    scfa_benchmark_record_fault(runner-workspace both "${workspace}" "no writable checkout" "workspace write access"
      "restore checkout permissions on the allocated runner")
  endif()
  if(NOT available_blocks MATCHES "^[1-9][0-9]*$")
    scfa_benchmark_record_fault(runner-disk both "${workspace}" "no available blocks reported" "writable runner storage"
      "restore free space or replace the runner")
  endif()
  set(${out} "${faults}" PARENT_SCOPE)
endfunction()

function(scfa_benchmark_admit_fork_runner)
  if(CMAKE_HOST_WIN32)
    return()
  endif()
  scfa_environment(workspace GITHUB_WORKSPACE)
  set(programs 0)
  set(available_blocks "")
  if(NOT workspace STREQUAL "")
    scfa_ask(storage WHY "the checkout's host must supply build scratch space" EACH_END_BECAUSE "unavailable storage is a runner-admission fault"
      COMMAND df -Pk "${workspace}" ERROR_QUIET)
    set(programs 1)
    if(storage_END STREQUAL "0" AND storage MATCHES "[ \t]+([0-9]+)[ \t]+[0-9]+%[ \t]")
      set(available_blocks "${CMAKE_MATCH_1}")
    endif()
  endif()
  scfa_benchmark_admit_runner(faults "${workspace}" "${available_blocks}")
  scfa_benchmark_show_phase(P3 0 "${programs}" "${faults}")
endfunction()
