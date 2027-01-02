include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The step that records which command makes each object of the simulation. It reads the build files alone.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
include("${CMAKE_CURRENT_LIST_DIR}/../../../../base/marks/target.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../objects/objects-without-client.cmake")

# Sets <targets>, <sources>, <objects> and <where> to what the record is made from: the targets of Ninja, the files that are
# compiled, the objects that a program links, and the words that only a build for Windows has.
#
# On Windows the objects are some of the whole engine's: cmake/engine/objects/whole-engine-cut-to-simulation.cmake.
function(_scfa_simulation_as_configured targets sources objects where)
  get_target_property(linked scfa_sim SCFA_OBJECTS)
  if(SCFA_PLATFORM_WINDOWS)
    get_target_property(compiled scfa_engine SOURCES)
    scfa_client_only_sources(client)
    list(REMOVE_ITEM compiled ${client})
    get_target_property(built scfa_engine BINARY_DIR)
    get_target_property(folder scfa_engine SOURCE_DIR)
    set(${targets} scfa_engine PARENT_SCOPE)
    set(${where} "-DSOURCES_FOLDER=${folder}" "-DOBJECTS_FOLDER=${built}/CMakeFiles/scfa_engine.dir" PARENT_SCOPE)
  else()
    set(compiled "$<TARGET_GENEX_EVAL:scfa_sim,$<TARGET_PROPERTY:scfa_sim,SOURCES>>")
    set(${targets} scfa_sim PARENT_SCOPE)
    set(${where} "" PARENT_SCOPE)
  endif()
  set(${sources} "${compiled}" PARENT_SCOPE)
  set(${objects} "$<FILTER:${linked},EXCLUDE,\\.pch$>" PARENT_SCOPE)
endfunction()

# Sets SCFA_SIMULATION_COMMANDS to the record. Its target is scfa_simulation_commands.
function(scfa_add_simulation_commands_record)
  _scfa_simulation_as_configured(target sources objects where)
  set(folder "${PROJECT_BINARY_DIR}/gates/simulation-includes")
  file(GENERATE OUTPUT "${folder}/sources.txt" CONTENT "$<JOIN:${sources},\n>\n")
  file(GENERATE OUTPUT "${folder}/objects.txt" CONTENT "$<JOIN:${objects},\n>\n")
  set(raw "${folder}/commands-of-this-configure.fb")
  scfa_step(scfa_simulation_commands_raw DOES "Recording the compile commands of the simulation"
    BECAUSE "the check of what the simulation includes has to know the command behind each object"
    IN ${SCFA_SIMULATION_INCLUDES_NEEDS} "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/start-commands-recorder.cmake" "${folder}/sources.txt" "${folder}/objects.txt"
      "${PROJECT_BINARY_DIR}/build.ninja" "${PROJECT_BINARY_DIR}/CMakeCache.txt"
    OUT "${raw}"
    COMMAND "${CMAKE_COMMAND}" "-DSCFA_STARTS_ELSEWHERE=a copy of the game outside the checkout" "-DPROGRAM=${SCFA_SIMULATION_INCLUDES_PROGRAM}" "-DNINJA=${CMAKE_MAKE_PROGRAM}"
      "-DBUILD=${PROJECT_BINARY_DIR}" "-DTARGET=${target}" "-DSOURCES=${folder}/sources.txt"
      "-DOBJECTS=${folder}/objects.txt" "-DRECORD=${raw}" ${where} -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/start-commands-recorder.cmake")
  # Each configure writes the build files anew: the gate runs again only when a command is another one.
  set(SCFA_SIMULATION_COMMANDS "${folder}/commands.fb")
  scfa_copy_step(scfa_simulation_commands DOES "Comparing the compile commands of the simulation"
    BECAUSE "objects with unchanged commands need no new check of what they include"
    IN "${raw}" OUT "${SCFA_SIMULATION_COMMANDS}")
  return(PROPAGATE SCFA_SIMULATION_COMMANDS)
endfunction()
