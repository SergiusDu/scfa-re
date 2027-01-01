include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Whether a warning really stops a build. CMake gives each target the option by a property (scfa_warnings_stop), and says
# nothing when it knows none for a linker. So the compiler and the linker of this build get a planted warning: with the
# option of the row in cmake/settings/strict.cmake each has to fail over it, and without it each has to go on.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#old-ways
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")

# Sets <out> to an option of the linker of this build over which it only warns.
function(_scfa_planted_link_option out)
  if(SCFA_PLATFORM_WINDOWS)
    set(option -Wl,-Xlink=-scfa-planted) # "ignoring unknown argument"
  elseif(APPLE)
    set(option "-L${_scfa_try_folder}/scfa-planted") # "search path not found"
  else()
    set(option -Wl,-z,scfa-planted) # "unknown -z value"
  endif()
  set(${out} "${option}" PARENT_SCOPE)
endfunction()

# Runs the command in the variable <with>, which has the option of the row <row>, and that in <without>, out of which it
# is taken here, whoever gave it: the NDK's own toolchain file gives the linker's too.
function(_scfa_try_row row with without)
  scfa_setting_options(own ${row} "${SCFA_SETTINGS_PLACE}")
  list(REMOVE_ITEM ${without} ${own})
  _scfa_try_run(said ${without})
  if(NOT said STREQUAL "")
    scfa_fault(warning-stops FOUND "without the option of the row ${row} the planted warning stops the trial too: ${said}"
      NEEDED "a trial that shows what the row does" NEXT "Plant a warning over which this tool goes on")
  endif()
  _scfa_try_run(said ${with})
  if(NOT said MATCHES "planted")
    scfa_fault(warning-stops FOUND "this ${CMAKE_CXX_COMPILER_ID} or its linker goes on over a planted warning: ${said}"
      NEEDED "the row ${row} stops the build there" NEXT "Look up which option of this tool does it")
  endif()
endfunction()

# For the trial of the settings (try-settings.cmake), whose functions make the commands and run them.
function(scfa_try_warnings)
  if(NOT "WARNINGS" IN_LIST SCFA_SWITCHES_ON)
    return()
  endif()
  list(APPEND _scfa_try_for ours)
  _scfa_try_compile(stops Warns.cpp Warns-stops.obj)
  _scfa_try_compile(passes Warns.cpp Warns.obj)
  _scfa_try_row(warnings-stop stops passes)
  _scfa_planted_link_option(planted)
  # Library.obj, made by the trial before this one, has the two functions that the row call-hash calls everywhere.
  _scfa_try_link(link_stops Warns-stops.dll "" Warns.obj Library.obj)
  _scfa_try_link(link_passes Warns.dll "" Warns.obj Library.obj)
  list(APPEND link_stops ${planted})
  list(APPEND link_passes ${planted})
  _scfa_try_row(warnings-stop-link link_stops link_passes)
endfunction()
