# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# One step of a first checkout, of a made-up project from this disk: fetch, unpack or build.
#
#   cmake -DSTEP=fetch|unpack|build -DARCHIVE=<file> -DDIGEST=<SHA-256> -DWORK=<folder> -DCLANG=<path> -DNINJA=<path>
#     [-DINTERRUPT=ON -DEDGE_COMMAND=<path>] -P tests/launch/operation-receipts/bootstrap/bootstrap-step.cmake
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/receipt-of-each-operation.md
include("${CMAKE_CURRENT_LIST_DIR}/../../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../../../cmake/base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../../cmake/base/run/run.cmake")

function(_scfa_do_bootstrap_step)
  if(STEP STREQUAL "fetch")
    file(DOWNLOAD "file://${ARCHIVE}" "${WORK}/source.tar" EXPECTED_HASH "SHA256=${DIGEST}")
  elseif(STEP STREQUAL "unpack")
    file(ARCHIVE_EXTRACT INPUT "${WORK}/source.tar" DESTINATION "${WORK}/source")
    if(INTERRUPT)
      scfa_run(WHY "ends this step in the middle, as a person does" COMMAND "${EDGE_COMMAND}" interrupt-parent
        INPUT_FILE /dev/null)
      scfa_fault(program-end FOUND "the step goes on after it was told to end" NEEDED "that it is ended"
        NEXT "Look at interrupt-parent in edge/edge-command.cpp")
    endif()
  elseif(STEP STREQUAL "build")
    scfa_run(WHY "configures the unpacked project"
      COMMAND "${CMAKE_COMMAND}" -G Ninja -S "${WORK}/source" -B "${WORK}/build"
        "-DCMAKE_C_COMPILER=${CLANG}" "-DCMAKE_MAKE_PROGRAM=${NINJA}" INPUT_FILE /dev/null)
    scfa_run(WHY "builds the unpacked project" COMMAND "${CMAKE_COMMAND}" --build "${WORK}/build" -j 1
      INPUT_FILE /dev/null)
  else()
    scfa_fault(program-end FOUND "STEP is \"${STEP}\"" NEEDED "fetch, unpack or build" NEXT "Name one of them")
  endif()
endfunction()

_scfa_do_bootstrap_step()
