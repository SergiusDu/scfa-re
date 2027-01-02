include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Collects benchmark admission faults and prints the phase result before any later work can start.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#states-and-events

function(scfa_benchmark_record_fault check side place found needed next)
  math(EXPR fault_count "${fault_count} + 1")
  foreach(field IN ITEMS check side place found needed next)
    string(REPLACE "\n" "\\n" ${field} "${${field}}")
  endforeach()
  string(APPEND faults "STOP ${phase} ${check} ${side} ${place}: found ${found}, needed ${needed}, next ${next}\n")
  set(faults "${faults}" PARENT_SCOPE)
  set(fault_count "${fault_count}" PARENT_SCOPE)
endfunction()

function(scfa_benchmark_show_phase phase reads programs faults)
  if(NOT faults STREQUAL "")
    string(REGEX REPLACE "\n$" "" faults "${faults}")
    message("${faults}")
  endif()
  message("${phase}: files_read=${reads} programs_started=${programs}")
  if(NOT faults STREQUAL "")
    scfa_exit(2)
  endif()
endfunction()
