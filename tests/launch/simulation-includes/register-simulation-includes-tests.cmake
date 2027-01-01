include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Registers the tests of the check on what the simulation was compiled with. Each of them plants its own faults.
#
# A build has the simulation in one of two forms, and each form has its recorder of commands. The form of Windows, cut out of
# the whole engine, is tried on every system. The form with objects of its own is not tried in a build for Windows: its
# commands are words of a POSIX shell with POSIX paths, which that system does not have, and no build there makes any. The
# checks after the recorder are the same program for both forms, so the other three tests cover them there.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/marks/test-script.cmake")

# Registers <name>, whose script and words before it are <ARGN>.
function(_scfa_simulation_includes_test name breaks)
  get_target_property(flatc scfa_flatbuffers SCFA_FLATC)
  scfa_test_cmake(${name} LABEL Launch BREAKS "${breaks}"
    READS tests/launch/simulation-includes tools/architecture-guard/adapters/simulation-includes
      cmake/engine/gates/simulation-includes cmake/engine/gates/gates.cmake
      cmake/deps/flatbuffers
    COMMAND "-DPROGRAM=${SCFA_SIMULATION_INCLUDES_PROGRAM}" "-DFLATC=${flatc}"
      "-DWORK=${PROJECT_BINARY_DIR}/simulation-includes-tests/${name}"
      ${ARGN})
endfunction()

function(scfa_register_simulation_includes_tests)
  add_dependencies(scfa_launch_tests scfa_simulation_includes)
  if(TARGET scfa_flatc) # else it is one that was there
    add_dependencies(scfa_launch_tests scfa_flatc)
  endif()
  _scfa_simulation_includes_test(whole_engine_commands_record
    "a client's object can pass for one of the simulation, or one of the simulation is never looked at"
    -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/configured-commands/prove-whole-engine-record.cmake")
  set(forms whole_engine)
  if(NOT SCFA_PLATFORM_WINDOWS)
    list(APPEND forms own_objects)
    _scfa_simulation_includes_test(own_objects_commands_record
      "an object that another command compiled can pass for one of the simulation"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/configured-commands/prove-own-objects-record.cmake")
  endif()
  foreach(form IN LISTS forms)
    set(whole OFF)
    if(form STREQUAL "whole_engine")
      set(whole ON)
    endif()
    set(small_game "-DBUILD=${PROJECT_BINARY_DIR}" "-DSCFA_ROOT=${PROJECT_SOURCE_DIR}" "-DWHOLE_ENGINE=${whole}")
    _scfa_simulation_includes_test(${form}_reads_only_what_changed
      "each build looks at the whole simulation again, or misses the file that changed"
      ${small_game} -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/files-read-by-compiler/prove-only-what-changed-is-read.cmake")
    _scfa_simulation_includes_test(${form}_closed_file_stops_the_link
      "a game is linked whose simulation reads the mouse and keyboard of one player, and the others lose the game"
      ${small_game} -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/files-read-by-compiler/prove-closed-file-stops-the-link.cmake")
    _scfa_simulation_includes_test(${form}_wrong_evidence_is_refused
      "a log or record of another build passes for this one, and nobody has looked at the simulation"
      ${small_game} -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/files-read-by-compiler/prove-wrong-evidence-is-refused.cmake")
  endforeach()
endfunction()
