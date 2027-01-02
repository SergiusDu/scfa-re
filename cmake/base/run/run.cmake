include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Starts a program while a configure or a script runs. No end of a program is passed by: scfa_run takes 0 alone, scfa_ask
# the ends that are an answer, and a program that cannot start is a fault in both. Where no end of a program is a fault, the
# call says why, and what looks at the answer instead.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#failing-first-loud-seen
#
#   scfa_run(WHY "<why>" COMMAND <program> <arg>... [<option of execute_process>...])
#   scfa_ask(<out> WHY "<what is asked>" ENDS <number>... COMMAND <program> <arg>... [<option of execute_process>...])
#   scfa_ask(<out> WHY "<what is asked>" EACH_END_BECAUSE "<why no end is a fault>" COMMAND ...)
#
# COMMAND can be repeated: then each program reads what the one before it prints, and the end of each counts. scfa_ask sets
# <out> to what was printed and <out>_END to the end of the last program.
include("${CMAKE_CURRENT_LIST_DIR}/../marks/given.cmake")

# The words of the call are read in scfa_run and scfa_ask themselves: only the function that was called sees its own
# words one by one, with the empty ones; a list of them would lose those and cut each at `;`.

# Stops when an end in the list <found> is none of <ends>. <asked> is the WHY of the call, <said> what the program printed
# into a variable; what it printed on the screen stands above the fault.
function(_scfa_judge_ends program asked ends found said next)
  if(found STREQUAL "")
    set(found "no end at all")
  endif()
  foreach(end IN LISTS found)
    if(NOT end IN_LIST ends)
      list(JOIN ends " or " right)
      list(JOIN found ", " wrong)
      scfa_fault(program-end FOUND "${program} ended with ${wrong}; why it was started: ${asked}\n${said}"
        NEEDED "each program of the chain ends with ${right}" NEXT "${next}")
    endif()
  endforeach()
endfunction()

function(scfa_run)
  set(it_WHY "")
  set(it_ENDS "")
  set(it_EACH_END_BECAUSE "")
  set(it_COMMAND "")
  set(code "")
  set(wanted "")
  set(key "")
  math(EXPR _last "${ARGC} - 1")
  foreach(_index RANGE 0 ${_last})
    set(_word "${ARGV${_index}}")
    if(code STREQUAL "" AND _word MATCHES "^(WHY|ENDS|EACH_END_BECAUSE)$")
      set(key "${_word}")
      continue()
    elseif(code STREQUAL "" AND NOT _word STREQUAL "COMMAND")
      if(key STREQUAL "")
        scfa_fault(mark-missing FOUND "scfa_run(${_word} ...) begins with no mark" NEEDED "WHY, ENDS or EACH_END_BECAUSE, then COMMAND"
          NEXT "Say WHY \"...\" before the program")
      endif()
      list(APPEND it_${key} "${_word}")
      continue()
    endif()
    if(_word MATCHES "^(RESULTS?_VARIABLE|COMMAND_ERROR_IS_FATAL)$")
      scfa_fault(program-end FOUND "scfa_run(... ${_word} ...) judges the end of its program itself"
        NEEDED "an end that scfa_run judges" NEXT "Name the ends that are an answer: scfa_ask(<out> ... ENDS 0 1 ...)")
    endif()
    if(key MATCHES "^(OUTPUT|ERROR)_VARIABLE$")
      list(APPEND wanted "${_word}")
    endif()
    set(key "${_word}")
    if(NOT _word STREQUAL "COMMAND" AND it_COMMAND STREQUAL "")
      set(it_COMMAND "${_word}")
    endif()
    string(APPEND code " \"\${ARGV${_index}}\"")
  endforeach()
  cmake_path(GET it_COMMAND FILENAME program)
  scfa_look_at_marks(scfa_run "${program}" it)
  cmake_language(EVAL CODE "execute_process(${code} RESULTS_VARIABLE _found)")
  scfa_keep_note(program "${program}" "why: ${it_WHY}\nends: ${_found}")
  set(_said "")
  foreach(variable IN LISTS wanted)
    string(APPEND _said "${${variable}}\n")
    set(${variable} "${${variable}}" PARENT_SCOPE)
  endforeach()
  _scfa_judge_ends("${program}" "${it_WHY}" 0 "${_found}" "${_said}"
    "Cure what the program says. An end that is an answer needs scfa_ask, which names it")
endfunction()

function(scfa_ask out)
  set(it_WHY "")
  set(it_ENDS "")
  set(it_EACH_END_BECAUSE "")
  set(it_COMMAND "")
  set(code "")
  set(wanted "")
  set(key "")
  math(EXPR _last "${ARGC} - 1")
  foreach(_index RANGE 1 ${_last})
    set(_word "${ARGV${_index}}")
    if(code STREQUAL "" AND _word MATCHES "^(WHY|ENDS|EACH_END_BECAUSE)$")
      set(key "${_word}")
      continue()
    elseif(code STREQUAL "" AND NOT _word STREQUAL "COMMAND")
      if(key STREQUAL "")
        scfa_fault(mark-missing FOUND "scfa_ask(${_word} ...) begins with no mark" NEEDED "WHY, ENDS or EACH_END_BECAUSE, then COMMAND"
          NEXT "Say WHY \"...\" before the program")
      endif()
      list(APPEND it_${key} "${_word}")
      continue()
    endif()
    if(_word MATCHES "^(RESULTS?_VARIABLE|COMMAND_ERROR_IS_FATAL)$")
      scfa_fault(program-end FOUND "scfa_ask(... ${_word} ...) judges the end of its program itself"
        NEEDED "an end that scfa_ask judges" NEXT "Name the ends that are an answer: scfa_ask(<out> ... ENDS 0 1 ...)")
    endif()
    if(key MATCHES "^(OUTPUT|ERROR)_VARIABLE$")
      list(APPEND wanted "${_word}")
    endif()
    set(key "${_word}")
    if(NOT _word STREQUAL "COMMAND" AND it_COMMAND STREQUAL "")
      set(it_COMMAND "${_word}")
    endif()
    string(APPEND code " \"\${ARGV${_index}}\"")
  endforeach()
  cmake_path(GET it_COMMAND FILENAME program)
  scfa_look_at_marks(scfa_ask "${program}" it)
  cmake_language(EVAL CODE "execute_process(${code} OUTPUT_VARIABLE _said RESULTS_VARIABLE _found OUTPUT_STRIP_TRAILING_WHITESPACE)")
  scfa_keep_note(program "${program}" "asked: ${it_WHY}\nends: ${_found}")
  if(it_EACH_END_BECAUSE STREQUAL "")
    _scfa_judge_ends("${program}" "${it_WHY}" "${it_ENDS}" "${_found}" "${_said}"
      "Cure what the program says, or name this end in ENDS when it is an answer")
  endif()
  foreach(variable IN LISTS wanted)
    set(${variable} "${${variable}}" PARENT_SCOPE)
  endforeach()
  set(${out} "${_said}" PARENT_SCOPE)
  list(GET _found -1 end)
  set(${out}_END "${end}" PARENT_SCOPE)
  set(${out}_ENDS "${_found}" PARENT_SCOPE)
endfunction()
