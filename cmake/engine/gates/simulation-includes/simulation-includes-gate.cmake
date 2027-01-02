include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Whether an object of the simulation was compiled with a file of a module that is closed to it, by whatever way that file
# came in: through a header of a header, a forced include or the precompiled header. A program of ours reads what the
# compiler has read, so the rule on `#include` lines (scfa_simulation_includes_input) is held to the real build.
#
#   configured-commands      which command makes each object: read from the build files, before one of them runs
#   files-read-by-compiler   what each command has read: from the log of Ninja, after the last object
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
include("${CMAKE_CURRENT_LIST_DIR}/simulation-includes-program.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/configured-commands/record-commands-step.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/files-read-by-compiler/closed-folders-gate.cmake")

# Lets each of the programs <...> that this build has wait for the gate.
function(scfa_add_simulation_includes_gate)
  if(NOT CMAKE_GENERATOR STREQUAL "Ninja")
    message(STATUS "Only Ninja keeps what the compiler has read: what the simulation includes is not checked in this build")
    return()
  endif()
  scfa_add_simulation_includes_program()
  scfa_add_simulation_commands_record()
  scfa_add_closed_folders_gate()
  foreach(program IN LISTS ARGN)
    if(TARGET ${program})
      add_dependencies(${program} scfa_simulation_includes_gate)
    endif()
  endforeach()
  return(PROPAGATE SCFA_SIMULATION_INCLUDES_PROGRAM) # its tests start it
endfunction()
