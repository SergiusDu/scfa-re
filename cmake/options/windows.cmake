include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What a build for Windows can be told beside the settings of every system.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")

# x86 and x64 compute on the x87 unit; on x64 the software has the fast paths beside it, never its place. ARM64 has no such unit,
# so the software computes there, as on a Mac.
function(scfa_check_windows_processor)
  if(SCFA_SOFT_X87)
    scfa_fault(option-row FOUND "SCFA_SOFT_X87 is on for Windows"
      NEEDED "the x87 math that fits the processor: the Windows build picks it itself" NEXT "Leave SCFA_SOFT_X87 out")
  endif()
endfunction()

function(scfa_windows_engine_options)
  option(SCFA_SERVER_MODE "Build the client side of server-authoritative sessions (games on our servers)" ON)
  option(SCFA_SIM_ALONE "A build folder for headless and the server alone: they wait for the objects they link only" OFF)
  return(PROPAGATE SCFA_SERVER_MODE SCFA_SIM_ALONE)
endfunction()
