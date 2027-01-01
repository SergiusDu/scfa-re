include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Judges the commands of the Lua interpreter's files: they alone take the rows FOR interpreter.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#how-it-works
include("${CMAKE_CURRENT_LIST_DIR}/lua-interpreter-sources.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/needed-options.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/text/literal-in-pattern.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")

# Takes the options FOR interpreter out of the commands in the list <name>, in those of the interpreter's files alone: any
# other file that has one is judged as everybody's. Sets <out> to what is wrong, a text for people: one is missing there.
# <end> is the pattern of the end of a command.
function(scfa_interpreter_commands out name end)
  scfa_lua_interpreter_sources(sources)
  scfa_needed(options opposite compile ON interpreter)
  set(files "")
  foreach(file IN LISTS sources)
    scfa_literal(literal "${file}")
    string(REPLACE "/" "[/\\]+" literal "${literal}")
    list(APPEND files "${literal}")
  endforeach()
  list(JOIN files "|" files)
  set(its "${${name}}")
  set(rest "${${name}}")
  list(FILTER its INCLUDE REGEX "[/\\]src[/\\]+(${files})${end}")
  list(FILTER rest EXCLUDE REGEX "[/\\]src[/\\]+(${files})${end}")
  set(wrong "")
  if(its STREQUAL "")
    set(wrong "\n  no command compiles ${sources}, the files of the Lua interpreter (cmake/options/lua-interpreter-sources.cmake)")
  endif()
  foreach(option IN LISTS options)
    scfa_literal(literal "${option}")
    set(without "${its}")
    list(FILTER without EXCLUDE REGEX " ${literal} ")
    if(NOT without STREQUAL "")
      get_property(row GLOBAL PROPERTY "WHAT_${option}")
      string(APPEND wrong "\n  ${option} is missing in the command of ${sources} (${row})")
    endif()
    string(REPLACE " ${option} " " " its "${its}")
  endforeach()
  set(${name} "${rest}" ${its})
  set(${name} "${${name}}" PARENT_SCOPE)
  set(${out} "${wrong}" PARENT_SCOPE)
endfunction()

# Plants a command with the options and one without them, beside another file that has them.
function(scfa_prove_interpreter_commands end)
  scfa_needed(options opposite compile ON interpreter)
  if(NOT options)
    return() # nothing is asked of the interpreter in this build
  endif()
  list(JOIN options " " words)
  scfa_lua_interpreter_sources(sources)
  list(GET sources 0 file)
  foreach(plant IN ITEMS " ${words}" "")
    set(lines "x -a${plant} -b -c /a/src/${file}\"," "x -a ${words} -b -c /a/src/b.cpp\",")
    scfa_interpreter_commands(wrong lines "${end}")
    if((plant STREQUAL "" AND NOT wrong) OR (NOT plant STREQUAL "" AND wrong))
      scfa_fault(option-effect FOUND "the options \"${plant}\" of ${file} are judged wrongly: ${wrong}"
        NEEDED "a fault where they are missing, and none where they are" NEXT "Look at scfa_interpreter_commands")
    endif()
    if(NOT "${lines}" STREQUAL "x -a ${words} -b -c /a/src/b.cpp\",;x -a -b -c /a/src/${file}\",")
      scfa_fault(option-effect FOUND "the options of ${file} are taken out of other commands: ${lines}"
        NEEDED "that every other file is judged as everybody's" NEXT "Look at scfa_interpreter_commands")
    endif()
  endforeach()
endfunction()
