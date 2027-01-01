include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Turns a record of the check into JSON and back, with the schema compiler of the build, <FLATC>: a proof reads what a
# record says, and changes one thing in it to hand the check a wrong one.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
include("${CMAKE_CURRENT_LIST_DIR}/proof-steps.cmake")

# Sets COMMANDS_SCHEMA to the layout of the record of the commands, and READERS_SCHEMA to that of the graph of --graph.
function(scfa_name_record_schemas)
  set(program "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../tools/architecture-guard/adapters/simulation-includes")
  cmake_path(NORMAL_PATH program)
  set(COMMANDS_SCHEMA "${program}/configured-commands/recorded-compile-commands.fbs" PARENT_SCOPE)
  set(READERS_SCHEMA "${program}/compiled-files/simulation-file-readers.fbs" PARENT_SCOPE)
endfunction()

# Sets <out> to what the record <file> says, as JSON with each field.
function(scfa_record_as_json out schema file)
  cmake_path(GET file STEM name)
  set(folder "${WORK}/record-as-json")
  scfa_run(WHY "reads the record ${name}" COMMAND "${FLATC}" --json --strict-json --defaults-json --natural-utf8
    --size-prefixed -o "${folder}" "${schema}" -- "${file}")
  file(READ "${folder}/${name}.json" json)
  set(${out} "${json}" PARENT_SCOPE)
endfunction()

# Sets <out> to a file whose record says <json>, under <name>.
function(scfa_record_from_json out schema name json)
  set(folder "${WORK}/record-from-json")
  file(MAKE_DIRECTORY "${folder}")
  scfa_write("${folder}/${name}.json" CONTENT "${json}" WHY "a record is made from it with one thing wrong")
  scfa_run(WHY "makes the record ${name}" COMMAND "${FLATC}" --binary --strict-json --size-prefixed
    -o "${folder}" "${schema}" "${folder}/${name}.json")
  set(${out} "${folder}/${name}.fb" PARENT_SCOPE)
endfunction()
