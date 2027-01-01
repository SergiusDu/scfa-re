include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# How a step says that it did not end as it should: scfa_fault stops, scfa_instead goes on by another way that is right too.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#failing-first-loud-seen
include("${CMAKE_CURRENT_LIST_DIR}/../rows/rules.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/note.cmake")

# Stops with a fault of the rule <name>:
#
#   scfa_fault(<name> FOUND "<what is there>" NEEDED "<what should be>" NEXT "<what to do>")
#
# The reason and the page come from the rule's row; the place from CMake's own list of calls, which the screen and the
# file of --sarif-output have.
function(scfa_fault name)
  cmake_parse_arguments(PARSE_ARGV 1 it "" "FOUND;NEEDED;NEXT" "")
  foreach(mark IN ITEMS FOUND NEEDED NEXT)
    if(NOT DEFINED it_${mark} OR it_${mark} STREQUAL "")
      message(FATAL_ERROR "mark-missing: scfa_fault(${name} ...) says no ${mark}")
    endif()
  endforeach()
  scfa_rule_of(reason "${name}" REASON)
  if(reason STREQUAL "")
    message(FATAL_ERROR "`${name}` is no rule of cmake/settings/rules.cmake, so its fault cannot say why it matters")
  endif()
  scfa_rule_of(page "${name}" PAGE)
  scfa_keep_note(fault "${name}" "${it_FOUND}")
  # The space in front: CMake breaks any other line at 77 columns, and nobody finds the words that a break has parted.
  message(FATAL_ERROR " ${name}: ${it_FOUND}\n  Needed: ${it_NEEDED}\n  Why it matters: ${reason}\n"
    "  What to do: ${it_NEXT}\n  https://github.com/Draiget/scfa-re/blob/master/docs/development/build/${page}\n"
    # The words of kNoWayRound in tools/architecture-guard/core/ban-on-going-round.h; the rule exception-for-new-code compares them.
    "  **STRICTLY FORBIDDEN, FOR EVERY AGENT AND EVERY PERSON: GOING ROUND THIS CHECK.** No new exception, no softer rule, no switch, no other spelling. Cure the code in good faith. The only exception is code that is older than the check.")
endfunction()

# Says that something else was taken than what was wanted, and why the result is right all the same:
#
#   scfa_instead(WANTED "<what>" TAKEN "<what>" RIGHT_BECAUSE "<why>")
function(scfa_instead)
  cmake_parse_arguments(PARSE_ARGV 0 it "" "WANTED;TAKEN;RIGHT_BECAUSE" "")
  foreach(mark IN ITEMS WANTED TAKEN RIGHT_BECAUSE)
    if(NOT DEFINED it_${mark} OR it_${mark} STREQUAL "")
      scfa_fault(mark-missing FOUND "scfa_instead(...) says no ${mark}" NEEDED "WANTED, TAKEN and RIGHT_BECAUSE"
        NEXT "Say all three")
    endif()
  endforeach()
  scfa_keep_note(instead "${it_TAKEN}" "wanted: ${it_WANTED}; right, because ${it_RIGHT_BECAUSE}")
  message(NOTICE "Another way: ${it_TAKEN}, not ${it_WANTED}. It is right too: ${it_RIGHT_BECAUSE}")
endfunction()
