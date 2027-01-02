include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Compares the frozen inputs of both benchmark sides before either is configured.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#declared-differences
include("${CMAKE_CURRENT_LIST_DIR}/../../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/long-lists.cmake")

# Inputs are exact commits from the state resolver and scratch owned by the caller.
function(scfa_compare_frozen_build_inputs out program repository scratch baseline candidate)
  find_program(git_program NAMES git REQUIRED NO_CACHE)
  set(words "${program}" preflight "${git_program}" "${repository}" "${scratch}" "${baseline}" "${candidate}" ${ARGN})
  scfa_take_part(invocation words)
  if(words)
    scfa_fault(benchmark-question FOUND "the frozen-input question exceeds one command line"
      NEEDED "one complete comparison declaration" NEXT "Shorten the paths or the declaration")
  endif()
  set(refusals "")
  scfa_ask(sheet WHY "compare the frozen inputs before either build is configured" ENDS 0 1 ERROR_VARIABLE refusals
    COMMAND ${invocation})
  message("${sheet}${refusals}")
  set(${out} "${sheet}" PARENT_SCOPE)
  set(${out}_END "${sheet_END}" PARENT_SCOPE)
endfunction()
