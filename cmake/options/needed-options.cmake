include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What a command of the build has to have and must not have, by the rows of cmake/settings as they are at that moment. The gate
# of the settings (check-settings.cmake) reads it for its own plants, and again when `scfa benchmark` has exchanged a row.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks

# Sets <options> to those that a command of <kind> needs when it is one FOR the words behind them, and <opposite> to a
# regular expression for what would take one of them back: -fstrict-aliasing behind -fno-strict-aliasing, -fno-lto behind
# -flto=thin.
function(scfa_needed options opposite kind cxx)
  scfa_settings_with(rows ${kind} "${ON}" ${ARGN})
  set(needed "")
  set(against "")
  foreach(row IN LISTS rows)
    get_property(languages GLOBAL PROPERTY "SCFA_SETTING_${row}_LANGUAGES")
    if("${languages}" STREQUAL "CXX" AND NOT cxx)
      continue()
    endif()
    scfa_setting_options(its ${row} "${PLACE}")
    list(JOIN its " " together) # they stand side by side in a command
    scfa_fill_option(together "${together}" "${PROFILE}" "${PROFILE_NAMES}" "${SOURCE}")
    if(NOT together STREQUAL "")
      list(APPEND needed "${together}")
      set_property(GLOBAL PROPERTY "WHAT_${together}" "${row}")
    endif()
    set_property(GLOBAL APPEND PROPERTY IN_A_ROW ${its})
    foreach(option IN LISTS its)
      if(option MATCHES "^-mllvm ")
        set_property(GLOBAL APPEND PROPERTY NAMED_BY_A_ROW "${option}")
      endif()
      if(option MATCHES "^(/clang:)?-fno-([a-z0-9-]+)$")
        list(APPEND against "-f${CMAKE_MATCH_2}")
      elseif(option MATCHES "^(/clang:)?-f([a-z0-9-]+)(=.*)?$")
        list(APPEND against "-fno-${CMAKE_MATCH_2}")
      endif()
    endforeach()
  endforeach()
  list(REMOVE_DUPLICATES against)
  list(JOIN against "|" against)
  set(${options} "${needed}" PARENT_SCOPE)
  if(NOT against STREQUAL "")
    set(against "(/clang:)?(${against})")
  endif()
  set(${opposite} "${against}" PARENT_SCOPE)
endfunction()

# Sets what each command of the engine, <kind> compile or link, has to have and must not have, by the rows as they are now:
# <kind>_options and <kind>_opposite, and with _c those of a file in C.
function(scfa_read_what_is_needed kind)
  set(who everything engine own ours)
  if(kind STREQUAL "link")
    set(who everything programs)
  endif()
  scfa_needed(options opposite ${kind} ON ${who})
  scfa_needed(options_c opposite_c ${kind} OFF ${who})
  foreach(list IN ITEMS options opposite options_c opposite_c)
    set(${kind}_${list} "${${list}}" PARENT_SCOPE)
  endforeach()
endfunction()

# Sets <out> to <lines>, commands, as the row <number> of scfa_never has to judge them: when `scfa benchmark` has exchanged the row
# that it is TRIED_BY, or one of them, without the very words that this row has now, and only in commands of its <kind>, compile or
# link. Every other word is judged as in each build.
function(scfa_lines_for_never out number kind lines)
  get_property(rows GLOBAL PROPERTY SCFA_NEVER_${number}_TRIED_BY)
  get_property(said GLOBAL PROPERTY SCFA_OPTION_OVERRIDE_SAID)
  foreach(row IN LISTS rows)
    get_property(of_kind GLOBAL PROPERTY "SCFA_SETTING_${row}_KIND")
    if("row|${row}" IN_LIST said AND "${kind}" STREQUAL "${of_kind}")
      scfa_setting_options(its "${row}" "${PLACE}")
      foreach(option IN LISTS its)
        string(REPLACE " ${option} " " " lines "${lines}")
      endforeach()
    endif()
  endforeach()
  set(${out} "${lines}" PARENT_SCOPE)
endfunction()

# Sets <out> to what the first row of scfa_never says that refuses <command>, one of <kind>, as it is judged now, "" when none does.
function(scfa_refused_by_never out kind command)
  set(${out} "" PARENT_SCOPE)
  get_property(nevers GLOBAL PROPERTY SCFA_NEVERS)
  foreach(number IN LISTS nevers)
    scfa_lines_for_never(judged ${number} ${kind} "${command}")
    get_property(expression GLOBAL PROPERTY SCFA_NEVER_${number}_EXPRESSION)
    if(judged MATCHES "[ \"]${expression}[ \"]")
      get_property(what GLOBAL PROPERTY SCFA_NEVER_${number}_WHAT)
      set(${out} "${what}" PARENT_SCOPE)
      return()
    endif()
  endforeach()
endfunction()
