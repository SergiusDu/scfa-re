include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Declares what the build makes: a program or library, and a step of our own. Each says what it is for, or is refused.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#marks
#
#   scfa_target(<name> KIND <EXECUTABLE, or a type of add_library> FOR "<what it is for>"
#               [SOURCES <file>...] [ALIASES <name>...] [EXCLUDE_FROM_ALL])
#   scfa_step(<name> DOES "<what>" BECAUSE "<why it cannot be left out>" IN <file>... OUT <file>...
#             [READS <file with the list of what the command has read, as a compiler writes it>] COMMAND <program> ...)
#   scfa_step(<name> DOES "<what>" BECAUSE "<why>" AFTER <target> [OUT <file>...] COMMAND <program> ...)
#   scfa_copy_step(<name> DOES "<what>" BECAUSE "<why>" IN <file> OUT <file>)
#   scfa_step_each_time(<name> DOES "<what>" BECAUSE "<why>" EACH_TIME "<why no list of files says when>"
#             [OUT <file>...] COMMAND <program> ...)    each time that somebody builds <name> or what depends on it
#
# AFTER is for a step whose only changing input is the program that was linked; one with an input of its own says IN and
# OUT, else a change of it is never seen. COMMAND comes last and can be repeated.
include("${CMAKE_CURRENT_LIST_DIR}/given.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../rows/owners.cmake")
define_property(TARGET PROPERTY SCFA_FOR BRIEF_DOCS "What the target is for")
define_property(TARGET PROPERTY SCFA_NUMBER BRIEF_DOCS "The number that stays: layer, kind and name")

# Gives <target> its marks. Its number is <layer>/<kind>/<name>, with the layer of the file that declares it.
function(_scfa_mark_target target kind name purpose)
  scfa_who(who)
  scfa_layer_of(layer "${who}")
  set_target_properties(${target} PROPERTIES SCFA_FOR "${purpose}" SCFA_NUMBER "${layer}/${kind}/${name}")
endfunction()

function(scfa_copy_step name)
  cmake_parse_arguments(PARSE_ARGV 1 it "" "DOES;BECAUSE;IN;OUT" "")
  scfa_look_at_marks(scfa_copy_step "${name}" it)
  add_custom_command(OUTPUT "${it_OUT}"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${it_IN}" "${it_OUT}"
    DEPENDS "${it_IN}" COMMENT "${it_DOES}" VERBATIM)
  add_custom_target(${name} DEPENDS "${it_OUT}")
  _scfa_mark_target(${name} step "${name}" "${it_DOES}: ${it_BECAUSE}")
  set_target_properties(${name} PROPERTIES SCFA_STEP_INPUTS "${it_IN}" SCFA_STEP_OUTPUTS "${it_OUT}")
endfunction()

function(scfa_step_each_time name)
  cmake_parse_arguments(PARSE_ARGV 1 it "" "DOES;BECAUSE;EACH_TIME" "OUT;COMMAND")
  scfa_look_at_marks(scfa_step_each_time "${name}" it)
  if("" IN_LIST it_COMMAND) # a list written out loses it, and the program would get other words than the call says
    scfa_fault(mark-missing FOUND "scfa_step_each_time(${name} ...) gives its COMMAND an empty word"
      NEEDED "a word that says something" NEXT "Leave the word out, or write it with its name: -DNAME=")
  endif()
  set(made "")
  if(DEFINED it_OUT)
    set(made BYPRODUCTS ${it_OUT})
  endif()
  add_custom_target(${name} ${made} COMMAND ${it_COMMAND} COMMENT "${it_DOES}" WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}" VERBATIM)
  _scfa_mark_target(${name} step "${name}" "${it_DOES}: ${it_BECAUSE}. Each time: ${it_EACH_TIME}")
endfunction()

function(scfa_target name)
  cmake_parse_arguments(PARSE_ARGV 1 it "EXCLUDE_FROM_ALL" "FOR;KIND" "SOURCES;ALIASES")
  scfa_look_at_marks(scfa_target "${name}" it)
  set(all "")
  if(it_EXCLUDE_FROM_ALL)
    set(all EXCLUDE_FROM_ALL)
  endif()
  if(it_KIND STREQUAL "EXECUTABLE")
    add_executable(${name} ${all} ${it_SOURCES})
  else()
    scfa_value_of(sources it_SOURCES)
    add_library(${name} ${it_KIND} ${all} ${sources})
  endif()
  foreach(alias IN LISTS it_ALIASES)
    if(it_KIND STREQUAL "EXECUTABLE")
      add_executable(${alias} ALIAS ${name})
    else()
      add_library(${alias} ALIAS ${name})
    endif()
  endforeach()
  _scfa_mark_target(${name} target "${name}" "${it_FOR}")
endfunction()

function(scfa_step name)
  # ---- The marks, and the words from the first COMMAND on ----
  set(before "")
  set(code "")
  math(EXPR last "${ARGC} - 1")
  foreach(index RANGE 1 ${last})
    if(NOT code STREQUAL "" OR ARGV${index} STREQUAL "COMMAND")
      string(APPEND code " \"\${ARGV${index}}\"") # one by one: a list loses the empty ones and cuts at `;`
    else()
      string(APPEND before " \"\${ARGV${index}}\"")
    endif()
  endforeach()
  cmake_language(EVAL CODE "cmake_parse_arguments(it \"\" \"DOES;BECAUSE;AFTER;READS\" \"IN;OUT\" ${before})")
  scfa_look_at_marks(scfa_step "${name}" it)
  if(DEFINED it_AFTER AND DEFINED it_IN)
    scfa_fault(mark-missing FOUND "scfa_step(${name} ...) says AFTER and IN" NEEDED "IN and OUT, or AFTER alone"
      NEXT "Leave out AFTER: a change of IN would never be seen")
  endif()
  if(DEFINED it_IN AND NOT DEFINED it_OUT)
    scfa_fault(mark-missing FOUND "scfa_step(${name} ...) says IN and no OUT" NEEDED "the files that it makes"
      NEXT "Say OUT: without it the step runs in each build, and nobody can wait for it")
  endif()
  if(DEFINED it_READS AND DEFINED it_AFTER)
    scfa_fault(mark-missing FOUND "scfa_step(${name} ...) says AFTER and READS" NEEDED "IN, OUT and READS"
      NEXT "Leave out READS: a step after a link runs with each link, whatever it reads")
  endif()
  if(code STREQUAL "")
    scfa_fault(mark-missing FOUND "scfa_step(${name} ...) says no COMMAND" NEEDED "the program that does it"
      NEXT "Say it last: COMMAND <program> <arg>...")
  endif()
  # ---- The step proves its output: an old file goes before, and one that is not there after it is a fault ----
  set(clear "")
  set(prove "")
  if(DEFINED it_OUT)
    set(files "") # the step runs in the checkout, where a script has to start, and a name alone means the build folder
    foreach(file IN LISTS it_OUT)
      cmake_path(ABSOLUTE_PATH file BASE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
      list(APPEND files "${file}")
    endforeach()
    set(clear COMMAND "${CMAKE_COMMAND}" -E rm -f -- ${files})
    foreach(file IN LISTS files)
      list(APPEND prove COMMAND "${CMAKE_COMMAND}" -E compare_files "${file}" "${file}")
    endforeach()
  endif()
  if(DEFINED it_AFTER)
    set(made "")
    if(DEFINED it_OUT)
      set(made BYPRODUCTS ${it_OUT})
    endif()
    cmake_language(EVAL CODE "add_custom_command(TARGET ${it_AFTER} POST_BUILD
      \${clear} ${code} \${prove} \${made} COMMENT \"\${it_DOES}\" WORKING_DIRECTORY \"\${PROJECT_SOURCE_DIR}\" VERBATIM)")
    return()
  endif()
  set(reads "") # what the command itself says that it has read, as a compiler does
  if(DEFINED it_READS)
    set(reads DEPFILE "${it_READS}")
  endif()
  cmake_language(EVAL CODE "add_custom_command(OUTPUT \${it_OUT}
    \${clear} ${code} \${prove} DEPENDS \${it_IN} \${reads} COMMENT \"\${it_DOES}\"
    WORKING_DIRECTORY \"\${PROJECT_SOURCE_DIR}\" VERBATIM)")
  add_custom_target(${name} DEPENDS ${it_OUT})
  _scfa_mark_target(${name} step "${name}" "${it_DOES}: ${it_BECAUSE}")
  if(TARGET "${name}")
    set_property(TARGET ${name} PROPERTY SCFA_STEP_INPUTS "${it_IN}")
    set_property(TARGET ${name} PROPERTY SCFA_STEP_OUTPUTS "${files}")
  endif()
endfunction()
