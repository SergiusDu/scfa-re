include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Which switches of cmake/settings/modes.cmake go together in one build, for cmake/options/apply-settings.cmake.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#how-it-works
#
#   scfa_drop_switches_for_call_hashes(<list>)   takes out of the switches of the mode what the comparison with the original
#                                                game cannot have
#   scfa_look_at_switches()                      stops a build whose switches contradict each other
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")

# The comparison reads the size of each structure from the debug information (tools/retail-recorder/spec_compare.py), and
# LINE_TABLES leaves the structures out. ORDER_CHECK is code that the original game does not have.
function(scfa_drop_switches_for_call_hashes name)
  if(SCFA_CALL_HASH_BUILD)
    list(REMOVE_ITEM ${name} LINE_TABLES ORDER_CHECK)
    set(${name} "${${name}}" PARENT_SCOPE)
  endif()
endfunction()

# Each of these changes the code of the whole game for one purpose.
function(_scfa_look_at_builds_of_their_own)
  set(own "")
  foreach(switch IN ITEMS SCFA_PGO_GENERATE SCFA_ASAN SCFA_TSAN SCFA_COVERAGE SCFA_CALL_HASH_BUILD)
    if(${switch})
      list(APPEND own ${switch})
    endif()
  endforeach()
  list(LENGTH own count)
  if(count GREATER 1)
    scfa_fault(option-effect FOUND "one build has ${own}" NEEDED "a build of its own for each of them"
      NEXT "Turn all but one off")
  elseif(count AND (SCFA_PROFILE OR SCFA_PGO_PROFILE OR SCFA_THINLTO))
    scfa_fault(option-effect FOUND "${own} looks at the code as it is written, and this build optimizes across files or by a profile"
      NEEDED "the code as it is written" NEXT "Turn SCFA_PROFILE, SCFA_PGO_PROFILE and SCFA_THINLTO off, as the presets for it do")
  endif()
endfunction()

# Needs SCFA_MODE_USED, SCFA_SETTINGS_SYSTEM and each switch as this build has it.
function(scfa_look_at_switches)
  if((SCFA_MODE_USED STREQUAL "MEMORY" AND NOT SCFA_ASAN) OR (SCFA_MODE_USED STREQUAL "RACES" AND NOT SCFA_TSAN) OR
      (SCFA_TSAN AND SCFA_PLATFORM_WINDOWS)) # the row races of cmake/settings/diagnose.cmake
    scfa_fault(option-effect FOUND "SCFA_ASAN or SCFA_TSAN is off or unknown to this compiler in a build of the mode ${SCFA_MODE_USED}: its tests would pass and have looked at nothing."
      NEEDED "the sanitizer of the mode to be on and known" NEXT "Take the option away, or another mode")
  endif()
  _scfa_look_at_builds_of_their_own()
  if(SCFA_CALL_HASH_BUILD AND SCFA_LINE_TABLES_ONLY)
    scfa_fault(option-effect FOUND "SCFA_LINE_TABLES_ONLY is on in a build that hashes the calls of each function: its comparison with the original game would misread each function that takes a structure"
      NEEDED "the whole debug information" NEXT "Turn SCFA_LINE_TABLES_ONLY off")
  endif()
  if(SCFA_COVERAGE AND NOT SCFA_ARCH_64BIT)
    scfa_fault(option-effect FOUND "SCFA_COVERAGE is on in a 32-bit build" NEEDED "a 64-bit build"
      NEXT "Take a preset for x64 or arm64")
  endif()
  if(SCFA_BOLT_RELOCS AND NOT SCFA_SETTINGS_SYSTEM STREQUAL "LINUX")
    scfa_fault(option-effect FOUND "SCFA_BOLT_RELOCS is on for ${SCFA_SETTINGS_SYSTEM}"
      NEEDED "Linux, the only system that llvm-bolt is tried on" NEXT "Turn SCFA_BOLT_RELOCS off")
  endif()
endfunction()
