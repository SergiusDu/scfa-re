# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Plants a file of the closed module in each way in which it can reach the simulation: the build stops before the link, the
# program that was there stays, and the build without the plant is whole again.
#
#   cmake -DBUILD=<build folder> -DPROGRAM=<scfa_simulation_includes> -DWORK=<folder> -DSCFA_ROOT=<folder> -DWHOLE_ENGINE=<ON or OFF>
#     -P tests/launch/simulation-includes/files-read-by-compiler/prove-closed-file-stops-the-link.cmake
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
include("${CMAKE_CURRENT_LIST_DIR}/../../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../small-game.cmake")

scfa_copy_small_game()
set(from "${SMALL_GAME}/src")
scfa_configure_small_game(1)
scfa_build_small_game("The first build")
file(GLOB program "${SMALL_BUILD}/headless" "${SMALL_BUILD}/headless.exe")
file(SHA256 "${program}" linked)

# <file> gets a line that brings in the closed header, <reader> is the source that the refusal names.
function(scfa_plant_closed_file way file reader)
  file(READ "${from}/${file}" before)
  scfa_write("${from}/${file}" WHY "the planted way into the simulation"
    CONTENT "#include \"${from}/input/ClientOnly.h\"\n${before}")
  scfa_build_small_game("${way}" "${reader}[^\n]* includes forbidden header [^\n]*ClientOnly[.]h")
  file(SHA256 "${program}" kept)
  if(NOT kept STREQUAL linked)
    scfa_simulation_proof_failed("${way}: the program was linked"
      "that the build stops before the link when the check refuses its simulation")
  endif()
  scfa_write("${from}/${file}" CONTENT "${before}" WHY "the plant is taken out again")
  scfa_build_small_game("${way}, taken out again")
endfunction()

scfa_plant_closed_file("By a line of the simulation" SmallSimulation.cpp "SmallSimulation[.]cpp")
scfa_plant_closed_file("Through two headers" late/Ordinary.h "SmallSimulation[.]cpp")
scfa_plant_closed_file("Through the precompiled header" PrecompiledBridge.h "")
scfa_plant_closed_file("Through the headers of the assembler file" AssemblyValue.h "AssemblyPart[.]S")
scfa_delete_proof_folder("${WORK}")
