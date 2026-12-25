include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Looks at the marks that a function was given: each that its row asks for is there and says something.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#marks
include("${CMAKE_CURRENT_LIST_DIR}/../rows/marks.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/fault.cmake")

# Sets <out> to ON when <text> says no more than <name> does: one word, or the name again.
function(_scfa_says_nothing out text name)
  foreach(each IN ITEMS text name)
    string(TOLOWER "${${each}}" ${each})
    string(REGEX REPLACE "[^a-z0-9]+" " " ${each} "${${each}}")
    string(STRIP "${${each}}" ${each})
  endforeach()
  set(${out} OFF PARENT_SCOPE)
  if(text STREQUAL name OR NOT text MATCHES " ")
    set(${out} ON PARENT_SCOPE)
  endif()
endfunction()

# Sets <out> to the text of a mark, "" when it was not given.
function(_scfa_mark_text out variable)
  set(text "")
  if(DEFINED ${variable})
    set(text "${${variable}}")
  endif()
  set(${out} "${text}" PARENT_SCOPE)
endfunction()

# Refuses the call <function>(<name> ...) when a mark of its row is missing, empty or private. The marks are the variables
# <prefix>_<mark> of the caller, as cmake_parse_arguments sets them.
function(scfa_look_at_marks function name prefix)
  scfa_marks_of(given ${function} GIVEN)
  scfa_marks_of(one_of ${function} ONE_OF)
  scfa_marks_of(plain ${function} PLAIN)
  foreach(mark IN LISTS given)
    _scfa_mark_text(text ${prefix}_${mark})
    if(text STREQUAL "")
      scfa_fault(mark-missing FOUND "${function}(${name} ...) says no ${mark}" NEEDED "each of: ${given}"
        NEXT "Say it: ${mark} \"...\"")
    endif()
  endforeach()
  set(some "")
  foreach(mark IN LISTS one_of)
    _scfa_mark_text(text ${prefix}_${mark})
    string(APPEND some "${text}")
  endforeach()
  if(one_of AND some STREQUAL "")
    scfa_fault(mark-missing FOUND "${function}(${name} ...) says none of ${one_of}" NEEDED "one of them"
      NEXT "Say what it makes, or behind which program it runs")
  endif()
  foreach(mark IN LISTS given)
    if(mark IN_LIST plain)
      continue()
    endif()
    _scfa_mark_text(text ${prefix}_${mark})
    _scfa_says_nothing(nothing "${text}" "${name}")
    if(nothing)
      scfa_fault(mark-empty FOUND "${function}(${name} ...) has a ${mark} that says nothing: \"${text}\""
        NEEDED "what holds for this one alone" NEXT "Say it in some words")
    endif()
    if(text MATCHES "/Users/|/home/|[A-Za-z]:[/\\\\]|gh[pousr]_[A-Za-z0-9]")
      scfa_fault(mark-private FOUND "${function}(${name} ...) has a path, a person or a key in ${mark}"
        NEEDED "words that everybody may read" NEXT "Name the thing, not its place on somebody's computer")
    endif()
  endforeach()
endfunction()
