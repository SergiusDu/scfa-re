include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Keeps a benchmark question's pair count in the range represented by its schedule.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#states-and-events

function(scfa_benchmark_pair_count_fault out pairs)
  string(LENGTH "${pairs}" digits)
  set(fault "")
  if(NOT pairs MATCHES "^[1-9][0-9]*$" OR NOT pairs MATCHES "[02468]$" OR
     digits GREATER 10 OR (digits EQUAL 10 AND pairs STRGREATER "4294967295"))
    set(fault "a positive even unsigned 32-bit count")
  endif()
  set(${out} "${fault}" PARENT_SCOPE)
endfunction()
