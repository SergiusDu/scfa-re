include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Looks at the machine code of a program for the one instruction that turns the sign of a NaN.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md

# On ARM64 one instruction joins a product and a minus, and turns the sign of a NaN that a PC leaves alone. No program has
# one in the simulation: cmake/engine/gates/check-nan-sign.cmake looks at the linked machine code, in seconds. With SHARED_WITH_DRAWING
# only at the functions that the objects of the simulation and of its software x87 define. Only an optimized build says it.
function(scfa_check_nan_sign _target)
  if(NOT SCFA_ARCH_ARM64)
    return()
  endif()
  # On a Windows host Git brings it, beside the programs in PATH.
  set(_git "")
  if(DEFINED ENV{ProgramFiles})
    set(_git HINTS "$ENV{ProgramFiles}/Git/usr/bin")
  endif()
  find_program(SCFA_GREP grep ${_git} OPTIONAL)
  mark_as_advanced(SCFA_GREP)
  if(NOT SCFA_GREP OR NOT CMAKE_OBJDUMP OR NOT CMAKE_NM)
    scfa_fault(compiler-not-pinned FOUND "An ARM64 build looks at its machine code (cmake/engine/gates/check-nan-sign.cmake) with grep ('${SCFA_GREP}'), llvm-objdump ('${CMAKE_OBJDUMP}') and llvm-nm ('${CMAKE_NM}')."
      NEEDED "grep, llvm-objdump and llvm-nm"
      NEXT "Install what is missing, or name it: -DSCFA_GREP=<path>, -DCMAKE_OBJDUMP=<path>, -DCMAKE_NM=<path>. On Windows Git has grep in usr/bin.")
  endif()
  set(_options "-DOBJDUMP=${CMAKE_OBJDUMP}" "-DGREP=${SCFA_GREP}" "-DPROGRAM=$<TARGET_FILE:${_target}>")
  if("${ARGN}" STREQUAL "SHARED_WITH_DRAWING")
    set(_objects "${CMAKE_CURRENT_BINARY_DIR}/nan-sign-objects-$<CONFIG>.txt")
    set(_simulation "$<TARGET_OBJECTS:scfa_sim>;$<TARGET_OBJECTS:scfa_x87_soft>")
    file(GENERATE OUTPUT "${_objects}" CONTENT "\"$<JOIN:$<FILTER:${_simulation},EXCLUDE,[.]pch$>,\"\n\">\"\n")
    list(APPEND _options "-DNM=${CMAKE_NM}" "-DSIMULATION=${_objects}")
  endif()
  add_custom_command(TARGET ${_target} POST_BUILD
    COMMAND "$<IF:$<CONFIG:Debug>,${CMAKE_COMMAND};-E;true,${CMAKE_COMMAND};${_options};-P;${PROJECT_SOURCE_DIR}/cmake/engine/gates/check-nan-sign.cmake>"
    COMMAND_EXPAND_LISTS
    COMMENT "Checking the machine code of ${_target} for a joined product and minus"
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    VERBATIM)
endfunction()
