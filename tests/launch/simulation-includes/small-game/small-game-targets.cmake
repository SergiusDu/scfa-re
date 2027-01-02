include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The targets of the small game, in both forms that a build of the game has: its CMakeLists.txt says which.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
include("${SCFA_ROOT}/cmake/base/marks/target.cmake")

# With WHOLE_ENGINE, says to the caller's folder that objects end as those for Windows, on every system that runs the test.
function(scfa_name_small_objects_as_windows)
  set(SCFA_PLATFORM_WINDOWS ${WHOLE_ENGINE} PARENT_SCOPE)
  if(WHOLE_ENGINE)
    set(CMAKE_CXX_OUTPUT_EXTENSION .obj PARENT_SCOPE)
    set(CMAKE_ASM_OUTPUT_EXTENSION .obj PARENT_SCOPE)
  endif()
endfunction()

# Where <library> looks for headers, and the one that each of its files gets first.
function(_scfa_small_headers library)
  target_include_directories(${library} PRIVATE "${PROJECT_SOURCE_DIR}/src/early" "${PROJECT_SOURCE_DIR}/src/late")
  target_precompile_headers(${library} PRIVATE
    "$<$<COMPILE_LANGUAGE:CXX>:${PROJECT_SOURCE_DIR}/src/EveryFile.h>")
endfunction()

# The simulation with objects of its own.
function(scfa_add_small_simulation)
  scfa_target(scfa_sim KIND OBJECT FOR "the small simulation, which the check looks at"
    SOURCES src/SmallSimulation.cpp src/Other.cpp src/AssemblyPart.S)
  _scfa_small_headers(scfa_sim)
  set_target_properties(scfa_sim PROPERTIES SCFA_OBJECTS "$<TARGET_OBJECTS:scfa_sim>")
endfunction()

# The whole engine, and the simulation cut out of it. Called in src, as the folder of the objects is a part of the proof.
function(scfa_add_small_engine)
  scfa_target(scfa_engine KIND OBJECT FOR "the whole small engine, of which the simulation is cut out"
    SOURCES SmallSimulation.cpp Other.cpp AssemblyPart.S SmallClient.cpp)
  _scfa_small_headers(scfa_engine)
  set(objects "$<FILTER:$<TARGET_OBJECTS:scfa_engine>,EXCLUDE,SmallClient[.]cpp[.]obj$>")
  scfa_target(scfa_sim KIND INTERFACE FOR "the objects of the small simulation, which the check looks at")
  target_sources(scfa_sim INTERFACE "$<FILTER:${objects},EXCLUDE,[.]pch$>")
  set_target_properties(scfa_sim PROPERTIES SCFA_OBJECTS "${objects}")
endfunction()

# In place of the lists of the game: cmake/engine/objects/objects-without-client.cmake.
function(scfa_client_only_sources out)
  set(${out} SmallClient.cpp PARENT_SCOPE)
endfunction()

# The program, which links only behind the real steps of the check.
function(scfa_add_small_program)
  set(compiled scfa_sim)
  if(WHOLE_ENGINE)
    set(compiled scfa_engine)
  endif()
  set_property(SOURCE src/SmallSimulation.cpp TARGET_DIRECTORY ${compiled}
    PROPERTY COMPILE_DEFINITIONS "SIM_ORDINARY=${SIM_ORDINARY}")
  scfa_target(headless KIND EXECUTABLE FOR "the program that may be linked only behind the check"
    SOURCES src/SmallProgram.cpp)
  target_link_libraries(headless PRIVATE scfa_sim)

  # In place of scfa_add_simulation_includes_program: the program is there already.
  set(SCFA_SIMULATION_INCLUDES_PROGRAM "${PROGRAM}")
  set(SCFA_SIMULATION_INCLUDES_NEEDS "${PROGRAM}")
  scfa_add_simulation_commands_record()
  scfa_add_closed_folders_gate()
  add_dependencies(headless scfa_simulation_includes_gate)
endfunction()
