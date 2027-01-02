include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Which functions of the system's math library the simulation may call: none that another system answers otherwise.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md
include("${CMAKE_CURRENT_LIST_DIR}/gates.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/math-check.cmake")

# The libm gate: the scfa_sim objects call no host libm transcendental outside tests/linux/libm_allowlist.txt; no
# program of <...> is built while one does, each alone: nobody builds headless for the other two. nm, objdump and the compiler are of one release, as only they read
# ThinLTO's objects, and a failure of one fails the gate:
# https://github.com/Draiget/scfa-re/blob/master/cmake/engine/gates/MathCalls.h
# The objects go in a file, as on a Windows host their list is longer than a command line may be: one file per
# configuration, without the precompiled header, which TARGET_OBJECTS lists and no nm reads.
function(scfa_add_libm_gate)
  # On Windows they are some of the whole engine's: objects/whole-engine-cut-to-simulation.cmake.
  get_target_property(_scfa_libm_gate_inputs scfa_sim SCFA_OBJECTS)
  # The software x87 where the simulation runs it: all of it without an x87 unit, and its fast paths on x86-64 (sim_FmaMath).
  # On Windows it is no library of its own: its objects are among those above, by objects/whole-engine-on-windows.cmake.
  if(NOT WIN32 AND (NOT SCFA_ARCH_X86 OR SCFA_SOFT_X87))
    list(APPEND _scfa_libm_gate_inputs "$<TARGET_OBJECTS:scfa_x87_soft>")
  endif()
  if(NOT CMAKE_NM OR NOT CMAKE_OBJDUMP)
    scfa_fault(compiler-not-pinned FOUND "The libm gate needs nm and objdump of the compiler's release (CMAKE_NM '${CMAKE_NM}', CMAKE_OBJDUMP '${CMAKE_OBJDUMP}')."
      NEEDED "nm and objdump of the compiler's release"
      NEXT "Restore the toolchain files named in the preset")
  endif()
  foreach(tool IN ITEMS "${CMAKE_NM}" "${CMAKE_OBJDUMP}" "${CMAKE_CXX_COMPILER}")
    if(NOT EXISTS "${tool}")
      scfa_fault(compiler-not-pinned FOUND "a compiler tool of the simulation math check is missing: '${tool}'"
        NEEDED "nm, objdump and clang from the build toolchain"
        NEXT "Restore the toolchain files named in the preset")
    endif()
  endforeach()
  # What the gate has to refuse, compiled as the simulation is and linked into nothing.
  scfa_target(scfa_libm_gate_planted KIND OBJECT EXCLUDE_FROM_ALL FOR "proves the simulation math check sees forbidden calls"
    SOURCES "${PROJECT_SOURCE_DIR}/tests/linux/LibmGatePlanted.cpp")
  target_link_libraries(scfa_libm_gate_planted PRIVATE scfa_sim_settings)
  set(_scfa_libm_gate_objects "$<FILTER:${_scfa_libm_gate_inputs},EXCLUDE,\\.pch$>")
  set(_scfa_libm_gate_list "${PROJECT_BINARY_DIR}/scfa_sim_objects-$<CONFIG>.rsp")
  file(GENERATE OUTPUT "${_scfa_libm_gate_list}" CONTENT "$<JOIN:${_scfa_libm_gate_objects},\n>\nend\n")
  set(_scfa_libm_gate_allowed "${PROJECT_SOURCE_DIR}/tests/linux/libm_allowlist.txt")
  set(_scfa_target "")
  if(DEFINED CMAKE_CXX_COMPILER_TARGET) # only a compiler that builds for another system has it
    set(_scfa_target "${CMAKE_CXX_COMPILER_TARGET}")
  endif()
  scfa_gate(scfa_sim_libm_gate
    COMMENT "Checking scfa_sim's libm transcendental calls against tests/linux/libm_allowlist.txt"
    COMMAND "${SCFA_GATES_PROGRAM}" math-calls "nm=${CMAKE_NM}" "objdump=${CMAKE_OBJDUMP}"
            "compiler=${CMAKE_CXX_COMPILER}" "target=${_scfa_target}" "allowed=${_scfa_libm_gate_allowed}"
            "planted=$<TARGET_OBJECTS:scfa_libm_gate_planted>" "objects=${_scfa_libm_gate_list}"
            "facts=${PROJECT_BINARY_DIR}/gates/math-calls-$<CONFIG>.txt"
    DEPENDS ${SCFA_GATES_NEEDS} "${CMAKE_NM}" "${CMAKE_OBJDUMP}" "${CMAKE_CXX_COMPILER}" "${_scfa_libm_gate_allowed}"
            "${_scfa_libm_gate_list}" "$<TARGET_OBJECTS:scfa_libm_gate_planted>" "${_scfa_libm_gate_objects}")
  set(programs "")
  foreach(program IN LISTS ARGN)
    if(TARGET ${program})
      list(APPEND programs ${program})
    endif()
  endforeach()
  scfa_need_math_check(scfa_sim_libm_gate ${programs})
endfunction()
