include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The gate over what the compiler has read for the simulation.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
include("${CMAKE_CURRENT_LIST_DIR}/../../gates.cmake")

# The target scfa_simulation_includes_gate. A folder that is not there yet is looked for all the same: the program says that
# the rule is off, and from the first file on it counts.
function(scfa_add_closed_folders_gate)
  # The mouse and keyboard of a player reach the simulation as commands of the game, never as a call:
  # https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#modules-of-the-game
  set(closed "${PROJECT_SOURCE_DIR}/src/input")
  list(TRANSFORM closed PREPEND "--closed;" OUTPUT_VARIABLE closed)
  get_target_property(objects scfa_sim SCFA_OBJECTS)
  scfa_gate(scfa_simulation_includes_gate
    COMMENT "Checking which files the simulation was compiled with"
    COMMAND "${SCFA_SIMULATION_INCLUDES_PROGRAM}" compiled --build "${PROJECT_BINARY_DIR}"
            --commands "${SCFA_SIMULATION_COMMANDS}" ${closed}
    DEPENDS ${SCFA_SIMULATION_INCLUDES_NEEDS} "${SCFA_SIMULATION_COMMANDS}" scfa_simulation_commands
            "$<FILTER:${objects},EXCLUDE,\\.pch$>")
endfunction()
