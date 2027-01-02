include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What the objects of the software x87 may call: the compiler's own support, and no math library.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md
include("${CMAKE_CURRENT_LIST_DIR}/gates.cmake")

# The software x87's objects (legacy/math/x87) call nothing but the compiler's own support: a
# host math library's results differ between hosts, and a call in a fast path costs more than the path.
# - __udivti3 and the like: 128-bit integers, in the compiler's runtime.
# - __start_asan_globals and __stop_asan_globals: the ends of AddressSanitizer's table of globals, from the linker.
# The programs of <...> that this build has are built after it.
function(scfa_add_x87_calls_gate)
  if(SCFA_ARCH_X86 AND NOT SCFA_SOFT_X87)
    return()
  endif()
  set(_scfa_x87_soft_calls "__float(un)?tidf|__u?(div|mod)ti3|bzero|mem(cpy|set|move)")
  string(APPEND _scfa_x87_soft_calls "|_GLOBAL_OFFSET_TABLE_|__stack_chk_(fail|guard)|__(asan|tsan|ubsan|llvm)_.*")
  string(APPEND _scfa_x87_soft_calls "|__(start|stop)_asan_globals")
  if(SCFA_ARCH_X64)
    # sim_FmaMath: what a fast path of X87SoftFma.cpp leaves undecided goes to a routine of fa::x87 in another object.
    string(APPEND _scfa_x87_soft_calls "|_ZN2fa3x87[0-9]+[A-Za-z0-9]+E[A-Za-z0-9_]*")
  endif()
  # Unoptimized code still refers to the exception runtime, though nothing in the files throws, and macOS probes the stack
  # for its larger frames.
  string(APPEND _scfa_x87_soft_calls
    "$<$<CONFIG:Debug>:|_Unwind_Resume|_ZSt9terminatev|__cxa_begin_catch|__gxx_personality_v0|__chkstk_darwin>")
  scfa_gate(scfa_x87_soft_calls_gate
    COMMENT "Checking that the software x87 calls no math library"
    COMMAND "${CMAKE_COMMAND}" "-DNM=${CMAKE_NM}" "-DAPPLE_NAMES=$<PLATFORM_ID:Darwin>"
            "-DOBJECTS=$<TARGET_OBJECTS:scfa_x87_soft>" "-DALLOWED=${_scfa_x87_soft_calls}"
            -P "${PROJECT_SOURCE_DIR}/cmake/engine/gates/check-object-calls.cmake"
    DEPENDS "${PROJECT_SOURCE_DIR}/cmake/engine/gates/check-object-calls.cmake" "${CMAKE_NM}" "$<TARGET_OBJECTS:scfa_x87_soft>")
  foreach(program IN LISTS ARGN)
    if(TARGET ${program})
      add_dependencies(${program} scfa_x87_soft_calls_gate)
    endif()
  endforeach()
endfunction()
