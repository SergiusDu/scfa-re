# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Shows with small made-up projects where the build of the game starts the next step although the one before it has made
# nothing, and which receipt would stop it. Only for macOS: the other systems were read, not tried.
#
#   cmake -DSCRATCH=<empty folder of a RAM disk> -DCLANG=<path> -DNINJA=<path> -DPATCHED_NINJA=<path> -DCCACHE=<path>
#     -DFLATC=<path> -DFLATBUFFERS_INCLUDE=<folder> [-DTRIAL=edge|cache|bootstrap]
#     -P tests/launch/operation-receipts/run-trials.cmake
#
# The disk has APFS: HFS+ keeps times in whole seconds, and Ninja then misses a source that was changed at once.
# PATCHED_NINJA is Ninja with edge/ninja-required-outputs.patch. One TRIAL needs only the programs that it starts.
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/receipt-of-each-operation.md
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/trial-steps.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/edge/cmake-edges.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/edge/ninja-edges.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/edge/ccache-edges.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/bootstrap/bootstrap-receipts.cmake")

function(_scfa_run_receipt_trials)
  set(trials edge cache bootstrap)
  if(TRIAL)
    if(NOT TRIAL IN_LIST trials)
      scfa_fault(program-end FOUND "TRIAL is ${TRIAL}" NEEDED "one of: ${trials}"
        NEXT "Name one, or leave out TRIAL for all")
    endif()
    set(trials "${TRIAL}")
  endif()
  trial_prepare(${trials})
  if("edge" IN_LIST trials)
    trial_cmake_edges()
    trial_ninja_edges()
    trial_patched_compile()
  endif()
  if("cache" IN_LIST trials)
    trial_ccache_edges()
  endif()
  if("bootstrap" IN_LIST trials)
    trial_bootstrap_receipts()
  endif()
endfunction()

_scfa_run_receipt_trials()
