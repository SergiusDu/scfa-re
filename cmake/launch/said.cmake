# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What a command of `scfa` says of its own work: no command, and no part of one, ends well without a word of what it ran
# and how many, or that there was nothing to do. cmake/launch/scfa.cmake asks at the end of each.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
include_guard()
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/environment.cmake")

# Keeps what this command did, for its last line `ok: ...`: each step with its number, or that there was nothing to do.
# A step with a log says it by itself. What is only shown (scfa_try) needs its word from the command that starts it.
function(scfa_did text)
  set_property(GLOBAL APPEND PROPERTY SCFA_DONE "${text}")
endfunction()

# Prints <text>, the answer that the command was asked for. Without a text: a program has just printed it.
function(scfa_show_answer)
  if(ARGC)
    scfa_print("${ARGV0}")
  endif()
  set_property(GLOBAL PROPERTY SCFA_ANSWERED ON)
endfunction()

# Says at the end of the command <command> what it did, and stops when nobody has said it. A dry run is asked too, so that
# the tests, which run no command in earnest, see each one.
function(scfa_say_what_was_done command)
  get_property(done GLOBAL PROPERTY SCFA_DONE)
  get_property(answered GLOBAL PROPERTY SCFA_ANSWERED)
  if(NOT done AND NOT answered)
    scfa_fault(command-silent FOUND "`${command}` ended, and has not said what it did"
      NEEDED "what it ran and how many, or that there was nothing to do"
      NEXT "Call scfa_did or scfa_show_answer (cmake/launch/said.cmake) where the command does its work, or has none")
  endif()
  if(NOT done)
    return()
  endif()
  scfa_environment(part SCFA_PART_OF) # the part of another command that this one is
  if(SCFA_DRY_RUN) # it has done nothing, and would do this
    set(part "dry run")
  elseif(part STREQUAL "")
    set(part ok)
  endif()
  list(JOIN done ", " done)
  message("${part}: ${done}")
endfunction()

# Runs `scfa <words>...` as the part <name> of this command, in a process of its own. It says itself what it did.
function(scfa_try_part status_out name)
  scfa_environment(mine SCFA_PART_OF)
  set(ENV{SCFA_PART_OF} "${name}")
  scfa_try(status cmake -P cmake/launch/scfa.cmake -- ${ARGN})
  set(ENV{SCFA_PART_OF} "${mine}")
  if(status EQUAL 0)
    scfa_did("${name}")
  endif()
  set(${status_out} "${status}" PARENT_SCOPE)
endfunction()
