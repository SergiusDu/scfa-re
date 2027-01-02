# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Builds the small game again and again: each change compiles and checks what hangs on it, and nothing else.
#
#   cmake -DBUILD=<build folder> -DPROGRAM=<scfa_simulation_includes> -DFLATC=<schema compiler> -DWORK=<folder>
#     -DSCFA_ROOT=<folder> -DWHOLE_ENGINE=<ON or OFF>
#     -P tests/launch/simulation-includes/files-read-by-compiler/prove-only-what-changed-is-read.cmake
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
include("${CMAKE_CURRENT_LIST_DIR}/../../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../record-as-json.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../small-game.cmake")

# Fails when the build of an unchanged small game runs a step of its simulation, of the check or of the link.
function(scfa_prove_nothing_runs label)
  set(steps "scfa_(sim|engine)[.]dir/|simulation-includes|\theadless")
  file(STRINGS "${SMALL_BUILD}/.ninja_log" before REGEX "${steps}")
  scfa_build_small_game("${label}")
  file(STRINGS "${SMALL_BUILD}/.ninja_log" after REGEX "${steps}")
  if(before STREQUAL "" OR NOT after STREQUAL before)
    scfa_simulation_proof_failed("${label}: a build without a change ran a step again.\n${SMALL_SAID}"
      "that it runs none")
  endif()
endfunction()

# Sets <out> to one spelling of <path>: Windows writes a path of a record with other strokes, and that of a file in
# small letters.
function(scfa_one_spelling_of_path out path)
  file(TO_CMAKE_PATH "${path}" path)
  if(CMAKE_HOST_WIN32)
    string(TOLOWER "${path}" path)
  endif()
  set(${out} "${path}" PARENT_SCOPE)
endfunction()

# Fails unless the file <header> was read for <source> alone. Without <source>: for none.
function(scfa_prove_read_for graph header)
  scfa_record_as_json(json "${READERS_SCHEMA}" "${graph}")
  scfa_one_spelling_of_path(wanted "${header}")
  set(readers NOTFOUND) # places in the objects of the graph
  string(JSON count LENGTH "${json}" files)
  math(EXPR last "${count} - 1")
  foreach(index RANGE ${last})
    string(JSON path GET "${json}" files ${index} path)
    scfa_one_spelling_of_path(path "${path}")
    if(path STREQUAL wanted)
      string(JSON readers GET "${json}" files ${index} readers)
    endif()
  endforeach()
  if(ARGC EQUAL 2)
    if(NOT readers STREQUAL "NOTFOUND")
      scfa_simulation_proof_failed("${header} is still in the graph" "that it is not, as nothing reads it any more")
    endif()
    return()
  endif()
  if(readers STREQUAL "NOTFOUND")
    scfa_simulation_proof_failed("${header} is not in the graph" "that it is read for ${ARGV2} alone")
  endif()
  string(JSON count LENGTH "${readers}")
  if(NOT count EQUAL 1)
    scfa_simulation_proof_failed("${header} was read for ${count} files" "that it is read for ${ARGV2} alone")
  endif()
  string(JSON number GET "${readers}" 0)
  string(JSON source GET "${json}" objects ${number} source)
  scfa_one_spelling_of_path(found "${source}")
  scfa_one_spelling_of_path(expected "${ARGV2}")
  if(NOT found STREQUAL expected)
    scfa_simulation_proof_failed("${header} was read for ${source}" "that it is read for ${ARGV2}")
  endif()
endfunction()

scfa_copy_small_game()
set(from "${SMALL_GAME}/src")
set(graph "${WORK}/graph.fb")
scfa_name_record_schemas()
scfa_configure_small_game(1)
scfa_build_small_game("The first build")
scfa_check_small_game(said "${graph}")
if(NOT said MATCHES " 3 simulation objects and 1 precompiled headers ")
  scfa_simulation_proof_failed("the check has looked at other objects:\n${said}"
    "three objects of the simulation and one precompiled header, neither the client nor the program")
endif()
scfa_prove_read_for("${graph}" "${from}/Bridge.h" "${from}/SmallSimulation.cpp")
scfa_prove_read_for("${graph}" "${from}/late/Ordinary.h" "${from}/SmallSimulation.cpp")
scfa_prove_read_for("${graph}" "${from}/AssemblyValue.h" "${from}/AssemblyPart.S")
scfa_prove_read_for("${graph}" "${from}/input/ClientOnly.h")

scfa_prove_nothing_runs("Nothing changed")
scfa_configure_small_game(1)
scfa_prove_nothing_runs("The same configure again")

scfa_write("${from}/late/Ordinary.h" WHY "a header of the small game changes"
    CONTENT "constexpr int ordinary = 2;\n")
scfa_build_small_game("A header behind a header changed")
scfa_small_game_compiled(SmallSimulation.cpp)

scfa_write("${from}/early/Ordinary.h" WHY "a header of the small game changes"
    CONTENT "constexpr int ordinary = 3;\n") # found first from now on
scfa_configure_small_game(2)
scfa_build_small_game("The command of one file changed")
scfa_small_game_compiled(SmallSimulation.cpp)
scfa_check_small_game(said "${graph}")
scfa_prove_read_for("${graph}" "${from}/early/Ordinary.h" "${from}/SmallSimulation.cpp")
scfa_prove_read_for("${graph}" "${from}/late/Ordinary.h")

scfa_configure_small_game(0)
scfa_build_small_game("An include was switched off")
scfa_small_game_compiled(SmallSimulation.cpp)
scfa_check_small_game(said "${graph}")
scfa_prove_read_for("${graph}" "${from}/early/Ordinary.h")
scfa_delete_proof_folder("${WORK}")
