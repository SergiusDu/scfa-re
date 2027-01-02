include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The words that a file of cmake/launch/checks may call, for check-files.cmake beside it.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#
# In place of the functions in cmake/launch/check-part.cmake, these only note the commands and the needs.

function(note property text)
  set_property(GLOBAL APPEND PROPERTY "SCFA_CHECK_WORD_${property}" "${text}")
endfunction()

function(clear_notes)
  foreach(property IN LISTS ARGN)
    set_property(GLOBAL PROPERTY "SCFA_CHECK_WORD_${property}" "")
  endforeach()
endfunction()

# Notes the command <line>, which has <values>... of `check` in it, with the needs that it has. A need counts only when
# the file has named it before.
function(note_command line)
  note(LINES "${line}")
  set(uses "")
  foreach(value IN LISTS ARGN)
    string(REGEX REPLACE "[<>]" "" value "${value}")
    list(APPEND uses "${value}")
  endforeach()
  string(REGEX MATCH "^[^ ]+" program "${line}")
  if(program STREQUAL "./gradlew")
    list(APPEND uses SYSTEM PROGRAMS:java)
  elseif(program MATCHES "^<BUILD>/" AND SCFA_CHECK_PRESET MATCHES "^android-")
    list(APPEND uses SYSTEM MACHINE)
  elseif(NOT program MATCHES "/|^(cmake|ctest|python3|node)$") # `check` itself needs these four
    list(APPEND uses "PROGRAMS:${program}")
  endif()
  if(line MATCHES " --preset (linux|macos)-")
    list(APPEND uses SYSTEM:${CMAKE_MATCH_1} TOOLCHAIN)
  elseif(line MATCHES " --preset android-| -DANDROID=ON( |$)")
    list(APPEND uses ANDROID)
  elseif(line MATCHES " --preset (clang|windows)-")
    list(APPEND uses SYSTEM:windows)
  elseif(line MATCHES " -DX64=<FOLDER> ") # it starts what the part built for this processor
    list(APPEND uses SYSTEM:linux MACHINE:x64)
  elseif(line MATCHES " -P cmake/(launch/check-presets|engine/gates/check-sources)\\.cmake( |$)")
    list(APPEND uses TOOLCHAIN)
  endif()
  get_property(needs GLOBAL PROPERTY SCFA_CHECK_WORD_NEEDS)
  foreach(use IN LISTS uses)
    if(NOT ";${needs};" MATCHES ";${use}[:;]")
      note(LACKS "${use}")
    endif()
  endforeach()
endfunction()

function(scfa_check_run)
  set(words ${ARGV})
  # Without what only sets the scene: the folder and the environment.
  while("${words}" MATCHES "^cmake;-E;(chdir|env);")
    list(POP_FRONT words program option kind)
    if(kind STREQUAL "chdir")
      list(POP_FRONT words)
    endif()
    while("${words}" MATCHES "^[A-Z_]+=")
      list(POP_FRONT words)
    endwhile()
  endwhile()
  list(JOIN words " " line)
  string(REGEX MATCHALL "<(TEXT)>" values "${ARGV}")
  note_command("${line}" ${values})
endfunction()

function(scfa_check_step)
  scfa_check_run(${ARGV})
endfunction()

function(scfa_check_step_that_downloads)
  scfa_check_run(${ARGV})
endfunction()

function(scfa_check_configure preset)
  set(SCFA_CHECK_PRESET "${preset}" PARENT_SCOPE)
  scfa_check_run(cmake --preset ${preset} ${ARGN})
endfunction()

function(scfa_check_build)
  scfa_check_run(cmake --build --preset ${ARGV})
endfunction()

function(scfa_check_command)
  cmake_parse_arguments(of "" FOR "" ${ARGV})
  note(LINES "-") # one of scfa-re, so its words are not in the workflow
  if(of_FOR)
    note(WORDS "${of_FOR}")
  endif()
endfunction()

function(scfa_check_lint)
  note(LINES "-")
  note(WORDS "scfa check script-lint")
endfunction()

function(scfa_check_games)
  note(LINES "-")
  set_property(GLOBAL PROPERTY SCFA_CHECK_WORD_WHOLE ON)
endfunction()

function(scfa_check_run_on_github reason)
  scfa_check_run(${ARGN})
endfunction()

function(scfa_check_job job)
  note(JOBS "${job}")
  set_property(GLOBAL PROPERTY SCFA_CHECK_WORD_NEEDS "") # each job says its own
endfunction()

function(scfa_check_built_by job)
  note(BUILT_BY "${job}")
endfunction()

function(scfa_check_only_asked reason)
  get_property(jobs GLOBAL PROPERTY SCFA_CHECK_WORD_JOBS)
  if(jobs)
    list(GET jobs -1 jobs)
  endif()
  note(ASKED "${jobs}")
endfunction()

function(scfa_check_setup)
  note(WORDS "${ARGV}")
endfunction()

function(scfa_check_only_on_github reason)
  if(NOT reason MATCHES "[a-z]+ [a-z]+")
    return()
  endif()
  note(LINES "-")
  if(ARGN)
    note(WORDS "${ARGN}")
  else()
    set_property(GLOBAL PROPERTY SCFA_CHECK_WORD_WHOLE ON)
  endif()
endfunction()

function(scfa_check_needs)
  cmake_parse_arguments(needs "ANDROID;TEXT;TOOLCHAIN" "MACHINE" "SYSTEM;PROGRAMS" ${ARGV})
  set(all "")
  foreach(kind ANDROID TEXT TOOLCHAIN MACHINE SYSTEM)
    if(needs_${kind})
      string(REPLACE ";" "," value "${needs_${kind}}")
      list(APPEND all "${kind}:${value}")
    endif()
  endforeach()
  list(TRANSFORM needs_PROGRAMS PREPEND "PROGRAMS:")
  list(APPEND all ${needs_PROGRAMS})
  if(DROP) # a need that PROVE takes away
    list(REMOVE_ITEM all "${DROP}")
  endif()
  if(all)
    note(NEEDS "${all}")
  endif()
endfunction()

function(scfa_change_head out)
  set(${out} "<value>" PARENT_SCOPE)
endfunction()

function(scfa_check_change_bounds base head)
  set(${base} "<value>" PARENT_SCOPE)
  set(${head} "<value>" PARENT_SCOPE)
endfunction()

function(scfa_changed_files out)
  set(${out} "<value>" PARENT_SCOPE)
endfunction()

function(scfa_lock)
endfunction()

function(scfa_unlock)
endfunction()

# Notes what the file <name> does.
function(read_file name)
  clear_notes(LINES LACKS NEEDS WORDS WHOLE JOBS BUILT_BY ASKED)
  cmake_language(EVAL CODE "function(scfa_run_check_recipe)\n${FILE_${name}}\nendfunction()")
  scfa_run_check_recipe()
endfunction()
