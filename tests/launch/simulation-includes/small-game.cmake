include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The small game of these tests: a copy of its own for each, configured and built with the tools of the build that runs them.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
include("${CMAKE_CURRENT_LIST_DIR}/proof-steps.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../parent-build-tools.cmake")

# Copies the small game to <WORK>. Sets SMALL_GAME to its sources, SMALL_BUILD to its build folder, SMALL_COMMANDS to the
# record of its commands, SMALL_FOLDER to the folder of its simulation's objects and SMALL_OBJECT to the ending of one.
function(scfa_copy_small_game)
  scfa_begin_proof_folder("${WORK}")
  file(COPY "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/small-game" DESTINATION "${WORK}")
  file(REAL_PATH "${WORK}/small-game" SMALL_GAME)
  set(SMALL_BUILD "${SMALL_GAME}/build")
  set(SMALL_COMMANDS "${SMALL_BUILD}/gates/simulation-includes/commands.fb")
  if(WHOLE_ENGINE)
    set(SMALL_FOLDER "${SMALL_BUILD}/src/CMakeFiles/scfa_engine.dir")
    set(SMALL_OBJECT .obj)
  else()
    set(SMALL_FOLDER "${SMALL_BUILD}/CMakeFiles/scfa_sim.dir/src")
    set(SMALL_OBJECT .o)
  endif()
  return(PROPAGATE SMALL_GAME SMALL_BUILD SMALL_COMMANDS SMALL_FOLDER SMALL_OBJECT)
endfunction()

# Configures it. <ordinary> is 1 when SmallSimulation.cpp includes Bridge.h, 0 when not; each other number does so too and only
# changes the command.
function(scfa_configure_small_game ordinary)
  scfa_parent_build_tools(tools "${BUILD}")
  scfa_run(WHY "configures the small game" COMMAND "${CMAKE_COMMAND}" -G Ninja ${tools} -S "${SMALL_GAME}" -B "${SMALL_BUILD}"
    -DCMAKE_BUILD_TYPE=Release "-DSCFA_ROOT=${SCFA_ROOT}" "-DPROGRAM=${PROGRAM}" "-DWHOLE_ENGINE=${WHOLE_ENGINE}"
    "-DSIM_ORDINARY=${ordinary}" OUTPUT_VARIABLE said)
endfunction()

# Builds its program. With <refused>, a regular expression, the build has to stop with these words, before the link.
function(scfa_build_small_game label)
  scfa_ask(said WHY "builds the small game: ${label}" ENDS 0 1
    COMMAND "${CMAKE_COMMAND}" --build "${SMALL_BUILD}" --target headless ERROR_VARIABLE errors)
  string(APPEND said "\n${errors}")
  if(ARGC EQUAL 1 AND NOT said_END EQUAL 0)
    scfa_simulation_proof_failed("${label}: the small game was not built.\n${said}" "that it is built")
  elseif(ARGC GREATER 1 AND (said_END EQUAL 0 OR NOT said MATCHES "${ARGV1}" OR said MATCHES "Linking CXX executable"))
    scfa_simulation_proof_failed("${label}: the build went on or said something else.\n${said}"
      "that it stops before the link with '${ARGV1}'")
  endif()
  set(SMALL_SAID "${said}" PARENT_SCOPE)
endfunction()

# Fails unless the last build compiled <file> alone.
function(scfa_small_game_compiled file)
  string(REGEX MATCHALL "Building [A-Z]+ object [^\r\n]+" compiled "${SMALL_SAID}")
  list(LENGTH compiled count)
  string(REPLACE "." "[.]" file "${file}")
  if(NOT count EQUAL 1 OR NOT compiled MATCHES "/${file}[.]o(bj)?$")
    scfa_simulation_proof_failed("compiled was: ${compiled}\n${SMALL_SAID}" "that only ${file} is")
  endif()
endfunction()

# Sets <out> to what the check says of the last build, with its graph in <graph>. With <refused> it has to stop with these
# words and leave the graph as it was.
function(scfa_check_small_game out graph)
  set(before "")
  if(EXISTS "${graph}")
    file(SHA256 "${graph}" before)
  endif()
  scfa_ask(said WHY "asks what the small simulation was compiled with" ENDS 0 1
    COMMAND "${PROGRAM}" compiled --build "${SMALL_BUILD}" --commands "${SMALL_COMMANDS}"
      --closed "${SMALL_GAME}/src/input" --graph "${graph}" ERROR_VARIABLE errors)
  string(APPEND said "\n${errors}")
  if(ARGC EQUAL 2 AND NOT said_END EQUAL 0)
    scfa_simulation_proof_failed("the check refuses a small game without a fault.\n${said}" "that it passes")
  elseif(ARGC GREATER 2)
    if(said_END EQUAL 0 OR NOT said MATCHES "${ARGV2}")
      scfa_simulation_proof_failed("the check went on or said something else.\n${said}" "that it stops with '${ARGV2}'")
    endif()
    set(after "")
    if(EXISTS "${graph}")
      file(SHA256 "${graph}" after)
    endif()
    if(NOT after STREQUAL before)
      scfa_simulation_proof_failed("a check that stopped has written another graph"
        "that the graph of the last whole check stays")
    endif()
  endif()
  set(${out} "${said}" PARENT_SCOPE)
endfunction()
