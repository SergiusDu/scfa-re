include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Whether `scfa benchmark` goes on after its sheet, which tools/benchmark-report writes. Only a clear yes is one.
#
# GUARDED(speed): that nothing is built or timed after a sheet that does not say yes.
#   Why: one build had no whole-program optimization, another one the stack protector, another one an assembler file of its own,
#     and the times were told as those of a library.
#   Guard: https://github.com/Draiget/scfa-re/blob/master/tests/launch/BenchmarkRules.cpp
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#states-and-events
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")

# Goes on when the sheet <sheet> says that the benchmark may start: its program has ended with 0 then.
function(scfa_judge_benchmark_sheet status sheet)
  if(status EQUAL 1)
    scfa_fault(benchmark-builds FOUND "both builds differ in more than was asked, or not in what was asked: the lines REFUSED and STOP above"
      NEEDED "two builds that differ in the question alone" NEXT "Cure the build, or ask another question. The whole sheet: ${sheet}")
  elseif(NOT status EQUAL 0)
    scfa_fault(benchmark-builds FOUND "nobody could look at both builds: the line above says why"
      NEEDED "a look at every command of the program" NEXT "Cure that first: what was not looked at is not equal")
  endif()
endfunction()
