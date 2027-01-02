# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Hands the check a record or a log that does not belong to the objects: it stops with the reason, and never says "nothing found".
#
#   cmake -DBUILD=<build folder> -DPROGRAM=<scfa_simulation_includes> -DFLATC=<schema compiler> -DWORK=<folder>
#     -DSCFA_ROOT=<folder> -DWHOLE_ENGINE=<ON or OFF>
#     -P tests/launch/simulation-includes/files-read-by-compiler/prove-wrong-evidence-is-refused.cmake
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
include("${CMAKE_CURRENT_LIST_DIR}/../../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../record-as-json.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../small-game.cmake")

# Checks the small game with the record <file> in place of its own, which has to end with <refused>.
function(scfa_refuse_record file refused)
  file(COPY_FILE "${file}" "${SMALL_COMMANDS}")
  scfa_check_small_game(said "${graph}" "${refused}")
  file(COPY_FILE "${WORK}/whole-record.fb" "${SMALL_COMMANDS}") # the next case begins with the right record
endfunction()

# The same with a record that says <json>.
function(scfa_refuse_commands_as_json json refused)
  scfa_record_from_json(file "${COMMANDS_SCHEMA}" wrong-commands "${json}")
  scfa_refuse_record("${file}" "${refused}")
endfunction()

# The same with a file that holds <text>.
function(scfa_refuse_text_as_record text refused)
  scfa_write("${WORK}/no-record" CONTENT "${text}" WHY "the check gets it in place of a record")
  scfa_refuse_record("${WORK}/no-record" "${refused}")
endfunction()

scfa_copy_small_game()
set(graph "${WORK}/graph.fb")
scfa_name_record_schemas()
scfa_configure_small_game(1)
scfa_build_small_game("The first build")
file(MAKE_DIRECTORY "${graph}.temporary-1") # another run is writing the same graph: it is left alone
scfa_write("${graph}.temporary-1/whole" CONTENT "half a graph\n" WHY "it stands for what another run is writing")
scfa_check_small_game(said "${graph}")
file(READ "${graph}.temporary-1/whole" other)
if(NOT other STREQUAL "half a graph\n")
  scfa_simulation_proof_failed("the check has changed the unfinished graph of another run" "that it leaves it alone")
endif()

# ---- The record ----
file(COPY_FILE "${SMALL_COMMANDS}" "${WORK}/whole-record.fb")
scfa_record_as_json(record "${COMMANDS_SCHEMA}" "${WORK}/whole-record.fb")
string(JSON count LENGTH "${record}" commands)
math(EXPR last "${count} - 1")
foreach(index RANGE ${last})
  string(JSON file GET "${record}" commands ${index} source)
  if(file MATCHES "[/\\]SmallSimulation[.]cpp$") # Windows writes the other stroke
    set(simulation ${index})
  endif()
endforeach()
string(JSON row GET "${record}" commands ${simulation})
string(JSON object GET "${row}" output)

file(MAKE_DIRECTORY "${WORK}/other-build")
string(JSON changed SET "${record}" commands ${simulation} directory "\"${WORK}/other-build\"")
scfa_refuse_commands_as_json("${changed}" "uses a different build directory")
string(JSON changed SET "${record}" commands ${simulation} output
  "\"${WORK}/other-build/SmallSimulation.cpp${SMALL_OBJECT}\"")
scfa_refuse_commands_as_json("${changed}" "simulation output outside the configured build")
if(NOT CMAKE_HOST_WIN32) # there a link to a folder needs rights that a player's computer does not give
  file(CREATE_LINK "${WORK}/other-build" "${SMALL_BUILD}/outside" SYMBOLIC)
  string(JSON changed SET "${record}" commands ${simulation} output
    "\"${SMALL_BUILD}/outside/SmallSimulation.cpp${SMALL_OBJECT}\"")
  scfa_refuse_commands_as_json("${changed}" "simulation output outside the configured build")
endif()
string(JSON changed SET "${record}" commands ${simulation} source "\"${SMALL_GAME}/src/SmallProgram.cpp\"")
scfa_refuse_commands_as_json("${changed}" "omits its configured source")
string(JSON changed SET "${record}" commands ${count} "${row}")
scfa_refuse_commands_as_json("${changed}" "duplicate configured simulation output")
string(JSON changed SET "${record}" commands "[]")
scfa_refuse_commands_as_json("${changed}" "compile commands is empty")
string(JSON changed SET "${record}" target "\"scfa_engine\"")
scfa_refuse_commands_as_json("${changed}" "is of another target: scfa_engine")
string(JSON changed SET "${record}" version 2)
scfa_refuse_commands_as_json("${changed}" "has the version 2, and this program reads 1")
scfa_refuse_record("${graph}" "is broken or of another format") # a whole record, but not of the commands
scfa_refuse_text_as_record("[" "is cut or no record")
scfa_refuse_text_as_record("${record}" "is cut or no record") # JSON, as the record was before

# ---- The log of Ninja ----
set(log "${SMALL_BUILD}/.ninja_deps")
file(COPY_FILE "${log}" "${WORK}/whole-log")
scfa_write("${WORK}/start-of-a-record" CONTENT "x" WHY "Ninja was ended while it wrote the next record of its log")
scfa_run(WHY "makes a log that ends in the middle of a record"
  COMMAND "${CMAKE_COMMAND}" -E cat "${WORK}/whole-log" "${WORK}/start-of-a-record" OUTPUT_FILE "${log}")
file(SHA256 "${log}" cut)
scfa_check_small_game(said "${graph}" "incomplete Ninja record header")
file(SHA256 "${log}" after)
if(NOT after STREQUAL cut)
  scfa_simulation_proof_failed("the check has changed the log of Ninja" "that it only reads it")
endif()
scfa_write("${log}" CONTENT "no log" WHY "the check gets a file that is no log")
scfa_check_small_game(said "${graph}" "missing Ninja dependency log signature")
scfa_delete("${WORK}/small-game/build/.ninja_deps" IN "${WORK}" WHY "the check finds no log at all")
scfa_check_small_game(said "${graph}" "[.]ninja_deps")
if(EXISTS "${log}")
  scfa_simulation_proof_failed("the check has made a log of its own" "that it only reads the one of Ninja")
endif()
file(COPY_FILE "${WORK}/whole-log" "${log}")
scfa_check_small_game(said "${graph}")

# An object that is newer than what the log says of it was made by another command.
file(TOUCH "${object}")
scfa_check_small_game(said "${graph}" "SmallSimulation[.]cpp: stale compiler dependencies")
scfa_delete_proof_folder("${WORK}")
