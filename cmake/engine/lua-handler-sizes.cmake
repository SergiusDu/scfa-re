# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1181
#
# Stops a link that made the instructions of the Lua interpreter large, which nothing else shows.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#failing-first-loud-seen
#
#   scfa_check_lua_handler_sizes(<program>)   each link of <program> for Linux or Android with a profile fails when an
#                                         instruction of the Lua interpreter has grown
#
# GUARDED(speed): the look at each program.
#   Why: an instruction ends in a jump to the next one's function (src/lua/LuaExecuteTail.inl). With a profile the
#     compiler guesses which one follows and copies it in, one into the other, unless the row interpreter-jumps of
#     cmake/settings/profile.cmake and the attribute noinline keep it from that. Nothing else shows it: the results are the
#     same, and the game is slower.
#   Evidence: copied into each other, the three below had 3,503 to 16,453 bytes, and a game with AIs took 6 % more
#     instructions than with 41 bytes each.
#   Guard: https://github.com/Draiget/scfa-re/blob/master/tests/launch/EffectRules.cpp keeps it in place.
#   To change it: a new name goes into the list below.
#   Not looked at: Windows, where the names are in the .pdb alone, and macOS, whose programs hold no sizes. Both have the
#     same row and the same attribute, and Android's ARM64 programs are compiled with the profile of macOS.

include("${CMAKE_CURRENT_LIST_DIR}/../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/run.cmake")

function(scfa_check_lua_handler_sizes program)
  if(NOT SCFA_PLATFORM_LINUX OR NOT "PROFILE" IN_LIST SCFA_SWITCHES_ON) # Android too
    return()
  endif()
  set(script "${CMAKE_CURRENT_FUNCTION_LIST_FILE}")
  scfa_step(${program}_lua_handler_sizes DOES "Checking ${program}: the Lua interpreter's instructions are small"
    BECAUSE "nothing else shows it: the results are the same and only the time grows" AFTER ${program}
    COMMAND "${CMAKE_COMMAND}" "-DPROGRAM=$<TARGET_FILE:${program}>" "-DNM=${CMAKE_NM}"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/lua-handler-sizes.cmake")
  set_property(TARGET ${program} APPEND PROPERTY LINK_DEPENDS "${script}")
endfunction()

if(NOT CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
  include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/target.cmake") # a script knows no targets, and would end there
  return()
endif()

# ---- The look at one program ----

set(most 256) # bytes; the largest of the three has 41
cmake_path(GET PROGRAM FILENAME own)
scfa_ask(symbols WHY "the size of each function of ${own}" ENDS 0 COMMAND "${NM}" -S "${PROGRAM}")
foreach(handler IN ITEMS LeanTailMove LeanTailLoadK LeanTailJmp)
  string(LENGTH "${handler}" length)
  if(NOT symbols MATCHES "[0-9a-f]+ ([0-9a-f]+) [tT] _ZL?${length}${handler}P")
    scfa_fault(option-effect FOUND "${own}: no function ${handler} is in it (src/lua/LuaExecuteTail.inl)"
      NEEDED "each instruction that cmake/engine/lua-handler-sizes.cmake looks at, by its name"
      NEXT "Give cmake/engine/lua-handler-sizes.cmake the new name")
  endif()
  math(EXPR size "0x${CMAKE_MATCH_1}")
  if(size GREATER most)
    scfa_fault(option-effect FOUND "${own}: ${handler}, an instruction of the Lua interpreter, has ${size} bytes: \
the compiler has copied the next ones into it, and unit scripts are slower"
      NEEDED "about 40 bytes, and ${most} at the most"
      NEXT "Look whether the row interpreter-jumps of cmake/settings/profile.cmake still reaches \
src/lua/LuaObject.cpp, and whether the functions of src/lua/LuaExecuteTail.inl are still noinline")
  endif()
endforeach()
