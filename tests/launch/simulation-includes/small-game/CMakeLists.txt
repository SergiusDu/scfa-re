# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# A small game with the real steps of the check: what its simulation was compiled with is looked at before `headless` links.
#
# A build has the simulation in one of two forms, and WHOLE_ENGINE chooses: OFF, its objects are those of scfa_sim; ON, as on
# Windows, they are some of scfa_engine, which holds the client too.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
include("${SCFA_ROOT}/cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION})
project(ScfaSimulationIncludesTest LANGUAGES C CXX ASM)
include("${SCFA_ROOT}/cmake/engine/gates/simulation-includes/configured-commands/record-commands-step.cmake")
include("${SCFA_ROOT}/cmake/engine/gates/simulation-includes/files-read-by-compiler/closed-folders-gate.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/small-game-targets.cmake")

scfa_name_small_objects_as_windows()
if(WHOLE_ENGINE)
  add_subdirectory(src)
else()
  scfa_add_small_simulation()
endif()
scfa_add_small_program()
