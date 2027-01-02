# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Added in our engine implementation.
#
#   scfa_check_x87_registers(<program>)   each link of the 32-bit <program> fails when an SSE register is read after an
#                                         x87 calculation without being written in between
#
# GUARDED(sim-parity): the look at each 32-bit program. tools/x87-registers/X87Registers.h says why, and what it does
# not see; tests/launch/X87RegistersTests.cpp shows that the reader finds the fault.
#   It reads the finished program because only the linker decides (ThinLTO) which x87 block stands inside which caller.
#   Cost: under two seconds for each link of a program with 9 MB of code.

include("${CMAKE_CURRENT_LIST_DIR}/../../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../base/text/matched.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/run/run.cmake")

if(NOT CMAKE_SCRIPT_MODE_FILE)
  include("${CMAKE_CURRENT_LIST_DIR}/../../base/tools/made-for-this-computer.cmake")

  # Makes the reader once, where its file is the property SCFA_X87_REGISTERS_PROGRAM.
  function(_scfa_add_x87_registers)
    set(source "${PROJECT_SOURCE_DIR}/tools/x87-registers/X87Registers.cpp")
    scfa_builds_for_another_system(another)
    if(another)
      scfa_program_for_this_computer(scfa_x87_registers program FOR "reads the disassembly of a 32-bit program"
        SOURCES "${source}" READS "${PROJECT_SOURCE_DIR}/tools/x87-registers/X87Registers.h")
    else()
      scfa_target(scfa_x87_registers KIND EXECUTABLE FOR "reads the disassembly of a 32-bit program" SOURCES "${source}")
      target_compile_features(scfa_x87_registers PRIVATE cxx_std_23)
      scfa_ours(scfa_x87_registers)
      set_target_properties(scfa_x87_registers PROPERTIES EXCLUDE_FROM_ALL ON FOLDER "Tools")
      set(program "$<TARGET_FILE:scfa_x87_registers>")
    endif()
    set_property(GLOBAL PROPERTY SCFA_X87_REGISTERS_PROGRAM "${program}")
  endfunction()

  function(scfa_check_x87_registers program)
    if(NOT TARGET scfa_x87_registers)
      _scfa_add_x87_registers()
    endif()
    get_property(reader GLOBAL PROPERTY SCFA_X87_REGISTERS_PROGRAM)
    add_dependencies(${program} scfa_x87_registers)
    set(script "${PROJECT_SOURCE_DIR}/cmake/engine/gates/x87-registers.cmake")
    set_property(TARGET ${program} APPEND PROPERTY LINK_DEPENDS "${script}" "${reader}")
    add_custom_command(TARGET ${program} POST_BUILD
      COMMAND "${CMAKE_COMMAND}" "-DOBJDUMP=${CMAKE_OBJDUMP}" "-DSYMBOLIZER=${SCFA_LLVM_ROOT}/bin/llvm-symbolizer${CMAKE_HOST_EXECUTABLE_SUFFIX}" "-DREADER=${reader}"
              "-DEXE=$<TARGET_FILE:${program}>"
              -P "${script}"
      COMMENT "Checking ${program}: no SSE register lives on over an x87 calculation"
      WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}" VERBATIM)
  endfunction()
  return()
endif()

scfa_ask(finds WHY "whether an SSE register lives on over an x87 calculation" ENDS 0 1
  COMMAND "${OBJDUMP}" -d --no-show-raw-insn --x86-asm-syntax=intel -j .text "${EXE}"
  COMMAND "${READER}"
  ERROR_VARIABLE said)
set(results "${finds_ENDS}")
if(results STREQUAL "0;0")
  return()
endif()
if(NOT results STREQUAL "0;1")
  message(FATAL_ERROR "${EXE} could not be checked for SSE registers that live on over an x87 calculation "
    "(llvm-objdump and the reader ended with ${results}): ${said}")
endif()

string(REGEX REPLACE "[ \t]+" " " finds "${finds}")
string(REGEX MATCHALL "[^\n]+\n[^\n]+" finds "${finds}")
list(LENGTH finds count)
list(SUBLIST finds 0 20 finds) # more of them say nothing new
set(places "")
foreach(find IN LISTS finds)
  string(REGEX MATCH "^ *([0-9a-f]+): ([^\n]*)\n *([0-9a-f]+): (.*)$" find "${find}")
  scfa_matched(matched_2 2 matched_4 4)
  set(where "x87 ${matched_2} at 0x${CMAKE_MATCH_1}, then ${matched_4} at 0x${CMAKE_MATCH_3}")
  # The function with the block, and the ones that it was inlined into, from the .pdb beside the program.
  scfa_ask(function WHY "which function has the block" EACH_END_BECAUSE "the build stops below, with or without the name"
    COMMAND "${SYMBOLIZER}" "--obj=${EXE}" -p "0x${CMAKE_MATCH_1}" ERROR_VARIABLE function_error)
  if(NOT function)
    set(function "a function without a name (${function_error})")
  endif()
  if(function MATCHES "[?][?]") # without the lines of the sources it is the nearest name, often a wrong one
    set(function "near ${function}")
  endif()
  string(REPLACE "\n" "\n   " function "${function}")
  string(APPEND places "\n  ${function}\n      ${where}")
endforeach()
message(FATAL_ERROR
  "${EXE}: a value stays in an SSE register over an x87 calculation, places: ${count}. The first ones:\n${places}\n\n"
  "  Why this stops the build: on a Mac with Apple silicon the 32-bit game can then compute with a wrong register,\n"
  "  and its player leaves the others' game. No test on another computer shows it.\n"
  "  What to do: write the x87 block of the first function named at each place with SCFA_X87\n"
  "  (src/legacy/math/X87Block.h), which tells the compiler to keep nothing there.\n"
  "  More: https://github.com/Draiget/scfa-re/blob/master/docs/development/RETAIL_REPLAY_PARITY.md")
