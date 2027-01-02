# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# The checks that stop a build (gates). Each is a step with inputs and a stamp, so that it runs when one of them has
# changed and not else: https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#how-the-gates-run
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
#
#   scfa_gate()          one gate.
#   SCFA_GATES_PROGRAM   the program for those that read many files (cmake/engine/gates), and
#   SCFA_GATES_NEEDS     what a gate that starts it has in DEPENDS.

include_guard(GLOBAL)
include("${CMAKE_CURRENT_LIST_DIR}/../../base/tools/made-for-this-computer.cmake")

# scfa_gate(<target> COMMENT <text> COMMAND <word>... DEPENDS <file>...)
#
# The target <target> runs the command when one of the files, the command itself or its last result has changed. A file
# that the command reads and that is not in DEPENDS is a change that nobody looks at: name the script, the lists and the
# tools too. A command that ends with an error stops the build and is run again by the next one.
function(scfa_gate target)
  cmake_parse_arguments(PARSE_ARGV 1 gate "" "COMMENT" "COMMAND;DEPENDS")
  if(NOT gate_COMMENT OR NOT gate_COMMAND OR NOT gate_DEPENDS OR gate_UNPARSED_ARGUMENTS)
    scfa_fault(mark-missing FOUND "scfa_gate(${target}) needs COMMENT, COMMAND and DEPENDS and nothing else"
      NEEDED "COMMENT, COMMAND and DEPENDS" NEXT "Say them, as the head of scfa_gate says")
  endif()
  file(MAKE_DIRECTORY "${PROJECT_BINARY_DIR}/gates")
  set(stamp "${PROJECT_BINARY_DIR}/gates/${target}-$<CONFIG>.stamp")
  add_custom_command(OUTPUT "${stamp}"
    # First: an object out of a cache can be older than the last stamp, and beside such a stamp Ninja takes a command
    # that has failed for one that has passed.
    COMMAND "${CMAKE_COMMAND}" -E rm -f "${stamp}"
    COMMAND ${gate_COMMAND}
    COMMAND "${CMAKE_COMMAND}" -E touch "${stamp}"
    DEPENDS ${gate_DEPENDS}
    COMMENT "${gate_COMMENT}"
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}" # where a script starts, by cmake/base/least.cmake
    VERBATIM)
  add_custom_target(${target} DEPENDS "${stamp}")
endfunction()

include("${CMAKE_CURRENT_LIST_DIR}/gate-program-sources.cmake")

function(scfa_add_gate_program)
  scfa_gate_program_sources(_scfa_gates_sources)
  scfa_builds_for_another_system(_scfa_gates_for_this_computer)
  if(_scfa_gates_for_this_computer)
    scfa_program_for_this_computer(scfa_gates SCFA_GATES_PROGRAM FOR "the checks of a build that read many files"
      SOURCES ${_scfa_gates_sources}
      READS "${PROJECT_SOURCE_DIR}/cmake/engine/gates/function-spelling.h"
        "${PROJECT_SOURCE_DIR}/cmake/engine/gates/gate-options.h"
        "${PROJECT_SOURCE_DIR}/cmake/engine/gates/host-system.h"
        "${PROJECT_SOURCE_DIR}/cmake/engine/gates/faf-game-version-check.h"
        "${PROJECT_SOURCE_DIR}/cmake/engine/gates/license-line-check.h"
        "${PROJECT_SOURCE_DIR}/cmake/engine/gates/platform-macro-check.h"
        "${PROJECT_SOURCE_DIR}/cmake/engine/gates/shared-field-check.h"
        "${PROJECT_SOURCE_DIR}/cmake/engine/gates/source-file-lines.h"
        "${PROJECT_SOURCE_DIR}/cmake/engine/gates/MathCalls.h"
        "${PROJECT_SOURCE_DIR}/cmake/engine/gates/math-call-reading.h"
        "${PROJECT_SOURCE_DIR}/cmake/engine/gates/System.h"
        "${PROJECT_SOURCE_DIR}/cmake/engine/gates/X87Includes.h"
        "${PROJECT_SOURCE_DIR}/src/scfa/core/algorithms/SHA256.h"
      INCLUDES "${PROJECT_SOURCE_DIR}/src")
  else()
    find_package(Threads REQUIRED)
    scfa_target(scfa_gates KIND EXECUTABLE FOR "checks the engine build and its sources" EXCLUDE_FROM_ALL
        SOURCES ${_scfa_gates_sources})
    target_compile_features(scfa_gates PRIVATE cxx_std_23)
    target_include_directories(scfa_gates PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(scfa_gates PRIVATE scfa_codegen Threads::Threads) # SHA256.cpp is a source of the engine
    scfa_ours(scfa_gates)
    set_target_properties(scfa_gates PROPERTIES FOLDER "Tools")
    set(SCFA_GATES_PROGRAM "$<TARGET_FILE:scfa_gates>")
  endif()
  # The file beside the target: that of an ExternalProject has none of its own.
  set(SCFA_GATES_NEEDS scfa_gates "${SCFA_GATES_PROGRAM}")

  # The commands of the compiler, whose file each configure writes anew: this copy is written only when they differ, so a
  # gate that hangs on it does not run for nothing.
  set(SCFA_COMPILE_COMMANDS "${PROJECT_BINARY_DIR}/gates/compile_commands.json")
  scfa_copy_step(scfa_gate_compile_commands DOES "Comparing the compile commands"
    BECAUSE "unchanged commands need no new check of the software x87 settings"
    IN "${PROJECT_BINARY_DIR}/compile_commands.json" OUT "${SCFA_COMPILE_COMMANDS}")
  return(PROPAGATE SCFA_GATES_PROGRAM SCFA_GATES_NEEDS SCFA_COMPILE_COMMANDS)
endfunction()
