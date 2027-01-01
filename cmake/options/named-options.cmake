# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Gives one target, or one part of the build, the options of the rows that it names: those FOR named in
# cmake/settings/named.cmake, and any other row that has to reach a target outside its group. What a whole group of targets
# gets is applied by cmake/options/apply-settings.cmake.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#how-it-works
include_guard(GLOBAL)
include("${CMAKE_CURRENT_LIST_DIR}/settings.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/write.cmake")

# Sets <out> to the place whose answers of the rows this build takes.
function(scfa_place_of_rows out)
  if(DEFINED SCFA_SETTINGS_PLACE)
    set(place "${SCFA_SETTINGS_PLACE}")
  elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin") # before the settings are applied, and in a project of its own
    set(place MACOS)
  else()
    string(TOUPPER "${CMAKE_SYSTEM_NAME}" place)
  endif()
  set(${out} "${place}" PARENT_SCOPE)
endfunction()

# scfa_named_options(<out> <kind> <row>... [WITH <word> <value> [<word> <value>]...])
# Sets <out> to the options of these rows of <kind> for this build, as target_compile_options, target_link_options and
# scfa_every_target take them. WITH says what stands for <word>, a placeholder of a row, as "<build>".
function(scfa_named_options out kind)
  cmake_parse_arguments(PARSE_ARGV 2 s "" "" "WITH")
  scfa_place_of_rows(place)
  set(options "")
  foreach(row IN LISTS s_UNPARSED_ARGUMENTS)
    get_property(is GLOBAL PROPERTY "SCFA_SETTING_${row}_KIND")
    get_property(verdict GLOBAL PROPERTY "SCFA_SETTING_${row}_VERDICT")
    if(NOT "${is}" STREQUAL kind OR NOT "${verdict}" STREQUAL "TAKEN")
      scfa_fault(option-row FOUND "scfa_named_options: cmake/settings has no row ${row} for ${kind} that is TAKEN"
        NEEDED "the name of a row, for the compiler or for the linker as it says" NEXT "Correct the name, or write the row")
    endif()
    scfa_setting_options(its "${row}" "${place}")
    get_property(languages GLOBAL PROPERTY "SCFA_SETTING_${row}_LANGUAGES")
    list(JOIN languages "," languages)
    foreach(option IN LISTS its)
      set(words ${s_WITH})
      while(words)
        list(POP_FRONT words word value)
        string(REPLACE "${word}" "${value}" option "${option}")
      endwhile()
      if(option MATCHES "<[a-z-]+>")
        scfa_fault(option-row FOUND "scfa_named_options: nothing stands for ${CMAKE_MATCH_0} in ${option} of the row ${row}"
          NEEDED "each placeholder of a row with its value" NEXT "Give it behind WITH, as WITH \"${CMAKE_MATCH_0}\" <value>")
      endif()
      scfa_option_has_two_words(two "${option}")
      if(two)
        string(PREPEND option "SHELL:")
      endif()
      if(kind STREQUAL "compile") # assembler and resource files take none of them
        set(option "$<$<COMPILE_LANGUAGE:${languages}>:${option}>")
      endif()
      list(APPEND options "${option}")
    endforeach()
  endforeach()
  set(${out} "${options}" PARENT_SCOPE)
endfunction()

# scfa_target_takes(<target> <PRIVATE|PUBLIC|INTERFACE> <kind> <row>...): the options of these rows go to one target.
function(scfa_target_takes target scope kind)
  scfa_named_options(options ${kind} ${ARGN})
  if(kind STREQUAL "link")
    target_link_options(${target} ${scope} ${options})
  else()
    target_compile_options(${target} ${scope} ${options})
  endif()
endfunction()

# scfa_every_target_takes(<kind> <row>... [WITH <word> <value>...]): they go to every target, those of the libraries too.
function(scfa_every_target_takes kind)
  scfa_named_options(options ${kind} ${ARGN})
  if(kind STREQUAL "link")
    scfa_every_target(LINK_OPTIONS ${options})
  else()
    scfa_every_target(COMPILE_OPTIONS ${options})
  endif()
endfunction()

# Writes what the rows <row>... say for this system into <file>, before a word of them gets its value, so that it is the same
# in every checkout. For what has to see that a row changed and does not see it in a command. Behind WITH stand lines that go
# with them.
function(scfa_write_rows file)
  cmake_parse_arguments(PARSE_ARGV 1 its "" "" WITH)
  set(text "")
  foreach(row IN LISTS its_UNPARSED_ARGUMENTS)
    foreach(kind IN ITEMS compile link)
      get_property(is GLOBAL PROPERTY "SCFA_SETTING_${row}_KIND")
      if("${is}" STREQUAL kind)
        scfa_place_of_rows(place)
        scfa_setting_options(options "${row}" "${place}")
        string(APPEND text "${row}: ${options}\n")
      endif()
    endforeach()
  endforeach()
  foreach(line IN LISTS its_WITH)
    string(APPEND text "${line}\n")
  endforeach()
  scfa_write("${file}" CONTENT "${text}" WHY "a row that decides what is in an object may have changed")
endfunction()
