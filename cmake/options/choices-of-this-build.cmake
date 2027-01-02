include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What a person or a preset chose for this build folder, and behind it what the mode says: the processor, the profile and
# the switches of cmake/settings/modes.cmake. The project's first file asks for it before cmake/options/apply-settings.cmake.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#how-it-works
include("${CMAKE_CURRENT_LIST_DIR}/settings.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/pgo-names.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/switches-that-fit.cmake")

# Gives each switch that nobody set the value that the mode says. Sets <out> to their variables, and these variables.
function(_scfa_take_switches out)
  get_property(of_mode GLOBAL PROPERTY "SCFA_MODE_${SCFA_MODE_USED}_SWITCHES")
  scfa_drop_switches_for_call_hashes(of_mode)
  get_property(switches GLOBAL PROPERTY SCFA_SWITCHES)
  set(taken "")
  foreach(switch IN LISTS switches)
    get_property(variable GLOBAL PROPERTY "SCFA_SWITCH_${switch}_VARIABLE")
    if(NOT variable)
      continue()
    endif()
    get_property(what GLOBAL PROPERTY "SCFA_SWITCH_${switch}_WHAT")
    set(${variable} "" CACHE STRING "${what}. ON, OFF, or empty: as SCFA_MODE says")
    set_property(CACHE ${variable} PROPERTY STRINGS "" ON OFF)
    if("${${variable}}" STREQUAL "")
      set(${variable} OFF)
      if(switch IN_LIST of_mode)
        set(${variable} ON)
      endif()
      list(APPEND taken ${variable})
    endif()
  endforeach()
  set(${out} "${taken}" PARENT_SCOPE)
  return(PROPAGATE ${taken})
endfunction()

# Sets each switch, SCFA_PROCESSOR, SCFA_PGO_PROFILE and SCFA_PGO_NAMES_USED for the folder that calls it.
function(scfa_take_choices_of_this_build)
  scfa_forget_old_defaults("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/pgo")
  set(SCFA_PGO_PROFILE "" CACHE FILEPATH "A profile of your own instead of the stored one")
  set(SCFA_PROCESSOR "" CACHE STRING "A row of cmake/settings/processors.cmake; empty is the one that starts everywhere")
  _scfa_take_switches(changed)
  if(SCFA_PGO_PROFILE)
    set(SCFA_PROFILE ON)
    list(APPEND changed SCFA_PROFILE)
  endif()
  message(STATUS "SCFA_MODE: ${SCFA_MODE_USED}")
  scfa_take_pgo_names(SCFA_PGO_NAMES_USED)
  return(PROPAGATE SCFA_PGO_NAMES_USED ${changed})
endfunction()
