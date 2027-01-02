# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# One source list for the engine's gates and the standalone source check.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
include("${CMAKE_CURRENT_LIST_DIR}/../../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION})
project(ScfaGates LANGUAGES CXX)

include(gate-program-sources.cmake)
include("../../base/marks/target.cmake")

function(scfa_add_standalone_gate_program)
  scfa_gate_program_sources(sources)
  cmake_path(SET root NORMALIZE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../..")
  find_package(Threads REQUIRED)
  scfa_target(scfa_gates KIND EXECUTABLE FOR "checks changed game-engine sources" SOURCES ${sources})
  target_compile_features(scfa_gates PRIVATE cxx_std_23)
  target_include_directories(scfa_gates PRIVATE "${root}/src")
  target_link_libraries(scfa_gates PRIVATE Threads::Threads)
  if(CMAKE_HOST_WIN32)
    target_compile_definitions(scfa_gates PRIVATE _CRT_SECURE_NO_WARNINGS)
  endif()
endfunction()

scfa_add_standalone_gate_program()
