include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Overrides one row of cmake/settings for one build folder, for the candidate of `scfa benchmark`. Everybody who reads the rows, the gate
# of the build too, sees the row as it is overridden, so all other settings are held as every day.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md

include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/given.cmake")

# Sets <out> to the options in <given>, which has commas between them. `-Wl,`, `-Wa,` and `-Wp,` hand on all that stands behind them, commas
# too, up to the next one of the three. `-mllvm` and `-Xclang` hand on the next word, and are one option with it, as in a row.
function(scfa_split_given_options out given)
  string(REGEX REPLACE ",(-W[lap],)" ";\\1" parts "${given}")
  set(options "")
  foreach(part IN LISTS parts)
    if(NOT part MATCHES "^-W[lap],")
      string(REPLACE "," ";" part "${part}")
    endif()
    list(APPEND options ${part})
  endforeach()
  string(REGEX REPLACE "(^|;)(-mllvm|-Xclang);" "\\1\\2 " options "${options}")
  set(${out} "${options}" PARENT_SCOPE)
endfunction()

# Sets <row> and <given> to the two halves of <question>, <row>[=<options>]. Stops when no build of any place can answer it, so that
# `scfa benchmark` asks this before it makes the first of its two.
function(scfa_split_question row given question)
  if(NOT question MATCHES "^([a-z][a-z0-9-]*)(=[^ ]+)?$")
    scfa_fault(benchmark-question FOUND "\"${question}\" in the words behind --option"
      NEEDED "<row> or <row>=<option>,<option>, and a space only between two rows"
      NEXT "Write the name of a row of cmake/settings, and behind = the options that it gets instead")
  endif()
  set(its_row "${CMAKE_MATCH_1}")
  string(REGEX REPLACE "^${its_row}=?" "" its_options "${question}")
  get_property(rows GLOBAL PROPERTY SCFA_ROWS)
  if(NOT its_row IN_LIST rows)
    scfa_fault(benchmark-question FOUND "cmake/settings has no row ${its_row}" NEEDED "a row that is there"
      NEXT "Look it up in docs/reference/build-options, which has all of them")
  endif()
  get_property(readers GLOBAL PROPERTY "SCFA_SETTING_${its_row}_FOR")
  if("x87" IN_LIST readers) # cmake/engine/gates/check-x87-commands.cmake would stop the build, after half of it is compiled
    scfa_fault(benchmark-question FOUND "the row ${its_row}, for the software x87 that the simulation computes with"
      NEEDED "a row that no result of the simulation hangs on" NEXT "Change it by the way of docs/development/X87_MATH.md, with its proofs")
  endif()
  set(${row} "${its_row}" PARENT_SCOPE)
  set(${given} "${its_options}" PARENT_SCOPE)
endfunction()

# Stops when one of <options> is a word that only a row may give (scfa_only_by_a_row), and the row <row>, which has <now>, has no such
# switch: the words of a question count as those of a row, so nothing else would refuse one that changes the arithmetic.
function(_scfa_refuse_inner_switches row now options)
  set(value "(=[^=,]*|[0-9]+)$") # another value of a switch that the row has is a question
  list(TRANSFORM now REPLACE "${value}" "")
  get_property(numbers GLOBAL PROPERTY SCFA_ONLY_BY_ROWS)
  foreach(option IN LISTS options)
    string(REGEX REPLACE "${value}" "" switch "${option}")
    if(switch IN_LIST now)
      continue()
    endif()
    foreach(number IN LISTS numbers)
      get_property(expression GLOBAL PROPERTY SCFA_ONLY_BY_ROW_${number}_EXPRESSION)
      get_property(what GLOBAL PROPERTY SCFA_ONLY_BY_ROW_${number}_WHAT)
      if("${option}" MATCHES "^(${expression})")
        scfa_fault(benchmark-question FOUND "\"${option}\", which the row ${row} does not have: ${what}"
          NEEDED "a row of its own for such a switch, with what it does to the arithmetic"
          NEXT "Has the row this switch in another spelling: write it as there. Else write a row into cmake/settings/untried.cmake, \
UNDECIDED, and ask for it by its name")
      endif()
    endforeach()
  endforeach()
endfunction()

# Overrides the row in <question>, for <place>, a list with one value of each dimension:
#   <row>            what is taken is left out, what is refused, undecided or untried is taken in
#   <row>=<options>  gets these options, with commas between them. One for the linker comes last, as all behind -Wl, is its own:
#                    optimize=-O2 or fold-equal=-Wl,--icf=none
# An empty question changes nothing. One that would change nothing stops.
function(scfa_override_option question place)
  if("${question}" STREQUAL "")
    return()
  endif()
  scfa_split_question(row given "${question}")
  get_property(verdict GLOBAL PROPERTY "SCFA_SETTING_${row}_VERDICT")
  scfa_setting_options(now "${row}" "${place}")
  if(given)
    scfa_split_given_options(options "${given}")
    _scfa_refuse_inner_switches("${row}" "${now}" "${options}")
  elseif("${verdict}" STREQUAL "TAKEN")
    set(options "")
  else()
    set(options "${now}")
  endif()
  if("${verdict}" STREQUAL "TAKEN" AND "${options}" STREQUAL "${now}")
    scfa_fault(benchmark-question FOUND "the row ${row} has just these options here: \"${now}\""
      NEEDED "options that make the candidate another build than the baseline" NEXT "Give others: ${row}=<option>")
  elseif(NOT "${verdict}" STREQUAL "TAKEN" AND "${options}" STREQUAL "")
    scfa_fault(benchmark-question FOUND "the row ${row}, ${verdict}, names no option for ${place}"
      NEEDED "the option to try" NEXT "Give it: ${row}=<option>")
  endif()
  set(was "")
  if("${verdict}" STREQUAL "TAKEN") # one that is not taken stands in no command yet
    set(was "${now}")
  endif()
  set(given_words "${options}")
  if("${options}" STREQUAL "")
    set(options "-- left out by SCFA_OPTION_OVERRIDE")
  endif()
  get_property(conditions GLOBAL PROPERTY "SCFA_ANSWERS_${row}")
  foreach(condition IN LISTS conditions)
    _scfa_store_answer("${row}" "${condition}" "${options}")
  endforeach()
  if(NOT "${verdict}" STREQUAL "TAKEN")
    _scfa_take_row("${row}")
  endif()
  list(TRANSFORM was PREPEND "was|")
  list(TRANSFORM given_words PREPEND "is|")
  set_property(GLOBAL APPEND PROPERTY SCFA_OPTION_OVERRIDE_SAID "row|${row}" ${was} ${given_words})
  message(STATUS "SCFA_OPTION_OVERRIDE: ${row} was \"${now}\" and is \"${options}\". This folder is a trial, never a release")
endfunction()

# Overrides each row of <questions>, which stand with a space between them.
function(scfa_override_options questions place)
  string(REPLACE " " ";" questions "${questions}")
  foreach(question IN LISTS questions)
    scfa_override_option("${question}" "${place}")
  endforeach()
endfunction()

# Sets <out> to the place of the build that is configured, as scfa_place does, and overrides the row that its cache names.
function(scfa_place_with_its_rows out)
  scfa_place(place ${ARGN})
  # What the row says without and with the question, for the sheet of `scfa benchmark`: nothing else may differ then.
  set(SCFA_OPTION_OVERRIDE "" CACHE STRING "A row of cmake/settings that this folder overrides, by `scfa benchmark`")
  if(SCFA_OPTION_OVERRIDE AND SCFA_RELEASED)
    scfa_fault(benchmark-question FOUND "SCFA_OPTION_OVERRIDE and SCFA_RELEASED are both on"
      NEEDED "the rows as they are in what is released" NEXT "Take one of the two away")
  endif()
  scfa_override_options("${SCFA_OPTION_OVERRIDE}" "${place}")
  get_property(said GLOBAL PROPERTY SCFA_OPTION_OVERRIDE_SAID)
  set(filled "")
  foreach(line IN LISTS said) # as the commands have them, with the files of this build: `-mllvm -x` is one option and two words
    string(REGEX REPLACE "[|].*$" "|" mark "${line}")
    string(REGEX REPLACE "^[^|]*[|]" "" words "${line}")
    string(REPLACE " " ";" words "${words}")
    foreach(word IN LISTS words)
      scfa_fill_option(word "${word}" "${SCFA_PGO_PROFILE_USED}" "${SCFA_PGO_NAMES_USED}" "${PROJECT_SOURCE_DIR}")
      list(APPEND filled "${mark}${word}")
    endforeach()
  endforeach()
  set(SCFA_OPTION_OVERRIDE_SAID "${filled}" CACHE INTERNAL "")
  set(${out} "${place}" PARENT_SCOPE)
endfunction()
