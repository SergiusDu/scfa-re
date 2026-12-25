include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Starts a program while a configure or a script runs. No end of a program is passed by: scfa_run takes 0 alone, scfa_ask
# the ends that are an answer, and a program that cannot start is a fault in both.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#failing-first-loud-seen
#
#   scfa_run(WHY "<why>" COMMAND <program> <arg>... [<option of execute_process>...])
#   scfa_ask(<out> WHY "<what is asked>" ENDS <number>... COMMAND <program> <arg>... [<option of execute_process>...])
#
# COMMAND can be repeated: then each program reads what the one before it prints, and the end of each counts. scfa_ask sets
# <out> to what was printed and <out>_END to the end of the last program.
include("${CMAKE_CURRENT_LIST_DIR}/../marks/given.cmake")

# Reads the words of the function that calls it from number <from> on: WHY and ENDS go to it_WHY and it_ENDS, all from the
# first COMMAND on to `code`, as words for cmake_language(EVAL), and the variables that the caller wants to `wanted`.
#
# A macro, as only its caller sees its own words one by one. A list of them would lose the empty ones and cut each at `;`.
macro(_scfa_read_program function from count)
  set(it_WHY "")
  set(it_ENDS "")
  set(it_COMMAND "")
  set(code "")
  set(wanted "")
  set(key "")
  math(EXPR _last "${count} - 1")
  foreach(_index RANGE ${from} ${_last})
    set(_word "${ARGV${_index}}")
    if(code STREQUAL "" AND _word MATCHES "^(WHY|ENDS)$")
      set(key "${_word}")
      continue()
    elseif(code STREQUAL "" AND NOT _word STREQUAL "COMMAND")
      if(key STREQUAL "")
        scfa_fault(mark-missing FOUND "${function}(${_word} ...) begins with no mark" NEEDED "WHY, ENDS, then COMMAND"
          NEXT "Say WHY \"...\" before the program")
      endif()
      list(APPEND it_${key} "${_word}")
      continue()
    endif()
    if(_word MATCHES "^(RESULTS?_VARIABLE|COMMAND_ERROR_IS_FATAL)$")
      scfa_fault(program-end FOUND "${function}(... ${_word} ...) judges the end of its program itself"
        NEEDED "an end that ${function} judges" NEXT "Name the ends that are an answer: scfa_ask(<out> ... ENDS 0 1 ...)")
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
  scfa_look_at_marks(${function} "${program}" it)
endmacro()

function(scfa_run)
  _scfa_read_program(scfa_run 0 ${ARGC})
  scfa_keep_note(program "${program}" "why: ${it_WHY}")
  cmake_language(EVAL CODE "execute_process(${code} COMMAND_ERROR_IS_FATAL ANY)")
  foreach(variable IN LISTS wanted)
    set(${variable} "${${variable}}" PARENT_SCOPE)
  endforeach()
endfunction()

function(scfa_ask out)
  _scfa_read_program(scfa_ask 1 ${ARGC})
  cmake_language(EVAL CODE "execute_process(${code} OUTPUT_VARIABLE _said RESULTS_VARIABLE _found OUTPUT_STRIP_TRAILING_WHITESPACE)")
  scfa_keep_note(program "${program}" "asked: ${it_WHY}\nends: ${_found}")
  foreach(end IN LISTS _found)
    if(NOT end IN_LIST it_ENDS)
      list(JOIN it_ENDS " or " ends)
      list(JOIN _found ", " found)
      scfa_fault(program-end FOUND "${program} ended with ${found}; it was asked: ${it_WHY}\n${_said}"
        NEEDED "each program of the chain ends with ${ends}"
        NEXT "Cure what the program says, or name this end in ENDS when it is an answer")
    endif()
  endforeach()
  foreach(variable IN LISTS wanted)
    set(${variable} "${${variable}}" PARENT_SCOPE)
  endforeach()
  set(${out} "${_said}" PARENT_SCOPE)
  list(GET _found -1 end)
  set(${out}_END "${end}" PARENT_SCOPE)
endfunction()
