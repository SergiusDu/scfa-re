include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What the C++ library is compiled and linked with, for Windows or for Linux: the options of the rows, and these as the text
# that LLVM's own build takes. make-once-for-windows.cmake makes the library with them, once for each system and processor row.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/stack/one-stack-on-every-system.md#the-library-is-a-part-of-the-game
include("${CMAKE_CURRENT_LIST_DIR}/../../options/settings.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")

# Sets, for the processor row <level> of <arch> on <system> (WINDOWS or LINUX), with the words <source>, <layer>, <work> and
# <library> still in them:
#   <out>_C, <out>_CXX, <out>_ASM  what a source of that language is compiled with: the options of cxx-library-objects, the
#                                  processor, and those of the engine, as its code can become a part of the simulation's
#   <out>_LINKED                   what libc++, libc++abi and LLVM libc get besides: the bitcode for the linker of the game
#   <out>_CHECKS                   what LLVM's build links its small tests with
# Every row of the engine and every one that ThinLTO needs is asked, so a new one reaches the library by itself.
function(_scfa_cxx_library_words out system arch level)
  scfa_place(place ${system} ${arch} ${level})
  scfa_setting_options(named cxx-library-objects "${place}")
  scfa_processor_options(processor ${system} ${level})
  foreach(language IN ITEMS C CXX ASM)
    set(words_${language} ${named} ${processor})
  endforeach()
  scfa_settings_with(rows compile "" engine)
  foreach(row IN LISTS rows)
    scfa_setting_options(options ${row} "${place}")
    scfa_setting_languages(languages ${row})
    foreach(language IN LISTS languages)
      list(APPEND words_${language} ${options})
    endforeach()
  endforeach()
  set(linked "")
  scfa_settings_by_switch(rows compile THINLTO VTABLES)
  foreach(row IN LISTS rows ITEMS cxx-library-bitcode)
    scfa_setting_options(options ${row} "${place}")
    list(APPEND linked ${options})
  endforeach()
  scfa_setting_options(checks cxx-library-checks "${place}")
  scfa_setting_options(instrumentation compiler-rt-instrumentation-link "${place}")
  foreach(language IN ITEMS C CXX ASM)
    set(${out}_${language} "${words_${language}}" PARENT_SCOPE)
  endforeach()
  set(${out}_LINKED "${linked}" PARENT_SCOPE)
  set(${out}_CHECKS "${checks}" PARENT_SCOPE)
  set(${out}_INSTRUMENTATION_CHECKS "${instrumentation}" PARENT_SCOPE)
endfunction()

# Sets <out> to the options <options> as one text, with a value for each <word>, which the arguments name in pairs. LLVM's
# build takes them as CMAKE_<LANG>_FLAGS, so they cannot be what scfa_named_options gives a target. There a blank divides two
# options, and a folder can have one in its name: each option that got a value stands in quotes, which the shell, the compiler
# and separate_arguments take away. So no row and no caller writes quotes of its own.
function(_scfa_filled_words out options)
  math(EXPR substitution_count "${ARGC} - 2")
  math(EXPR substitution_odd "${substitution_count} % 2")
  if(substitution_odd)
    scfa_fault(option-effect FOUND "_scfa_filled_words was given ${substitution_count} substitution words, an odd count"
      NEEDED "pairs of a word and its value, also for an empty value such as the system layer of Linux"
      NEXT "Look at its callers in cmake/deps/cxx-library/make-once-for-windows.cmake")
  endif()
  set(text "")
  foreach(option IN LISTS options)
    set(filled "${option}")
    # By number, not by a list: an empty value (the system layer of Linux) is an element that an unquoted list loses,
    # and what follows it then stands under the wrong word. ARGV<n> keeps the empty one, and a value with a blank.
    math(EXPR last_argument "${ARGC} - 2")
    foreach(index RANGE 2 ${last_argument} 2)
      set(word "${ARGV${index}}")
      math(EXPR value_index "${index} + 1")
      set(value "${ARGV${value_index}}")
      string(REPLACE "${word}" "${value}" filled "${filled}")
    endforeach()
    if(NOT filled STREQUAL option)
      set(filled "\"${filled}\"")
    endif()
    list(APPEND text "${filled}")
  endforeach()
  list(JOIN text " " text)
  set(${out} "${text}" PARENT_SCOPE)
endfunction()
