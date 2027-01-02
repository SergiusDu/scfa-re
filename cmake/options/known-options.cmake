# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Writes down which options a build tool has, by its own help, so that a page can say which of them nobody has looked at, and
# a raise shows what came, changed and went. After a raise of the tool, with the program of the new release:
#
#   cmake -DTOOL=<name> -DPROGRAM=<the program> -P cmake/options/known-options.cmake     then: cmake -P cmake/options/pages.cmake
#
# <name> is one of clang, clang-cl, llvm (the inner switches behind -mllvm; the program is clang), ld.lld, ld.lld-mingw, lld-link, ld64.lld,
# llvm-ar, clang-tidy, ccache, cmake (its variables), cmake-properties, cmake-options, ctest, ninja and ninja-tools (what stands
# behind -t). The file is docs/reference/build-options/known/<name>.txt: the release,
# then each option with a digest of what the help says about it.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#what-nobody-has-looked-at
include("${CMAKE_CURRENT_LIST_DIR}/../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/write.cmake")

# Sets <words> to how <tool> is asked for its options, "" for a tool that nobody knows.
function(_scfa_help_of words tool)
  set(clang --help-hidden)
  set(clang-cl --driver-mode=cl "/?")
  set(llvm -mllvm -help-list-hidden -x c -c /dev/null -o /dev/null)
  set(ld.lld --help)
  set(ld.lld-mingw -m i386pep --help)
  set(lld-link "/?")
  set(ld64.lld --help)
  set(llvm-ar --help)
  set(clang-tidy --list-checks "--checks=*")
  set(ccache --show-config)
  set(cmake --help-variable-list)
  set(cmake-properties --help-property-list)
  set(cmake-options --help)
  set(ctest --help)
  set(ninja --help)
  set(ninja-tools -t list)
  set(found "")
  if(DEFINED ${tool})
    set(found "${${tool}}")
  endif()
  set(${words} "${found}" PARENT_SCOPE)
endfunction()

# Sets <out> to the options in <text>, the help of <tool>: "<name> <digest of its text>" each, sorted. A name ends where its
# value begins: -falign-functions=
function(scfa_options_in out tool text)
  string(REPLACE ";" "," text "${text}")
  string(REPLACE "[" "(" text "${text}")
  string(REPLACE "]" ")" text "${text}")
  string(REPLACE "\n" ";" lines "${text}")
  set(options "")
  set(name "")
  set(about "")
  foreach(line IN LISTS lines ITEMS "  -the-end")
    set(new "")
    if(tool STREQUAL "ccache") # its values can name folders of a person
      if(line MATCHES "^\\([^)]*\\) ([a-z_]+) =")
        string(APPEND new "${CMAKE_MATCH_1}")
        set(line "")
      endif()
    elseif(tool MATCHES "^cmake(-properties)?$")
      if(line MATCHES "^([A-Z<][A-Za-z0-9_<>-]+)$")
        string(APPEND new "${CMAKE_MATCH_1}")
      endif()
    elseif(tool STREQUAL "ninja-tools")
      if(line MATCHES "^ *([a-z][a-z-]+)  ")
        string(APPEND new "${CMAKE_MATCH_1}")
      endif()
    elseif(tool STREQUAL "clang-tidy")
      if(line MATCHES "^ +([a-z][a-zA-Z0-9.-]+)$")
        string(APPEND new "${CMAKE_MATCH_1}")
      endif()
    elseif(line MATCHES "^  ?([-/][^ ,<(]+)")
      string(APPEND new "${CMAKE_MATCH_1}")
    endif()
    if(new STREQUAL "")
      string(APPEND about "${line}")
      continue()
    endif()
    if(NOT name STREQUAL "")
      string(REGEX REPLACE "[ \t]+" " " about "${about}")
      string(SHA256 digest "${about}")
      string(SUBSTRING "${digest}" 0 6 digest)
      list(APPEND options "${name} ${digest}")
    endif()
    set(name "")
    string(APPEND name "${new}") # a variable of CMake is called CACHE, which set() takes for a word of its own
    set(about "")
    string(APPEND about "${line}")
  endforeach()
  list(SORT options)
  list(REMOVE_DUPLICATES options)
  set(${out} "${options}" PARENT_SCOPE)
endfunction()

# Tells what came, changed and went from <old> to <new>, options with their digests.
function(scfa_tell_news tool old new)
  set(names "")
  foreach(which IN ITEMS old new)
    set(names_${which} ${${which}})
    list(TRANSFORM names_${which} REPLACE " [0-9a-f]+$" "")
  endforeach()
  set(came ${names_new})
  list(REMOVE_ITEM came ${names_old})
  set(went ${names_old})
  list(REMOVE_ITEM went ${names_new})
  set(changed ${new})
  list(REMOVE_ITEM changed ${old})
  list(TRANSFORM changed REPLACE " [0-9a-f]+$" "")
  list(REMOVE_ITEM changed ${came})
  foreach(which IN ITEMS came changed went)
    list(LENGTH ${which} count)
    list(JOIN ${which} " " words)
    message(STATUS "${tool}: ${count} ${which}: ${words}")
  endforeach()
endfunction()

# Asks <program>, the tool <tool>, and writes its list.
function(scfa_write_known tool program)
  _scfa_help_of(words "${tool}")
  if("${words}" STREQUAL "")
    scfa_fault(option-row FOUND "nobody knows how \"${tool}\" is asked for its options" NEEDED "a tool of the head of this file"
      NEXT "Add it to _scfa_help_of")
  endif()
  scfa_ask(version WHY "which release it is" EACH_END_BECAUSE "lld-link has another word for it, and its line is looked at below"
    COMMAND "${program}" --version ERROR_QUIET)
  string(REGEX MATCH "[0-9]+\\.[0-9]+(\\.[0-9]+)?" version "${version}")
  scfa_ask(text WHY "its options" EACH_END_BECAUSE "ninja ends its help with 1; how many options came is looked at below"
    COMMAND "${program}" ${words} ERROR_VARIABLE more)
  if(tool STREQUAL "ninja")
    string(APPEND text "\n${more}")
  endif()
  scfa_options_in(options "${tool}" "${text}")
  list(LENGTH options count)
  if(count LESS 5 OR NOT version)
    scfa_fault(option-row FOUND "the program for ${tool} names ${count} options, and its release is \"${version}\"" NEEDED "its whole help"
      NEXT "Start it by hand with ${words}, and correct cmake/options/known-options.cmake")
  endif()
  cmake_path(SET known NORMALIZE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../docs/reference/build-options/known/${tool}.txt")
  if(EXISTS "${known}")
    file(STRINGS "${known}" old)
    list(POP_FRONT old old_version)
    message(STATUS "${tool}: from ${old_version} to ${version}")
    scfa_tell_news("${tool}" "${old}" "${options}")
  endif()
  list(JOIN options "\n" text)
  scfa_write("${known}" CONTENT "${version}\n${text}\n" WHY "the options of ${tool}, by its own help")
  message(STATUS "${tool} ${version}: ${count} options")
endfunction()

if(CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
  scfa_write_known("${TOOL}" "${PROGRAM}")
endif()
