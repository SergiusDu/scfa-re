include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# A test that was skipped is no test that has passed, and ctest and GoogleTest count it as one. After each ctest of a check and
# each program that it starts by itself: the names of the skipped ones, and whether a row of tests/may-skip.tsv allows them here.
# tools/testwatch/TestEnd.cpp judges each GoogleTest program by the same list as it runs; what it does not start (a ctest
# script, a program that is no GoogleTest one, a program that a check starts by itself) is looked at here.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks

include("${CMAKE_CURRENT_LIST_DIR}/../base/text/matched.cmake")

# Sets <out> to what no test of this run did, by ctest's log, LastTest.log: "<name>" of a GoogleTest, as Suite.Test, or
# "<name of ctest>" of a script that said "skipped: ". One that is skipped among the others and then runs by itself
# (scfa_test_again) was not.
function(scfa_skipped_tests out log)
  set(names "")
  set(ran "")
  if(EXISTS "${log}")
    set(test "")
    file(STRINGS "${log}" lines REGEX "^([0-9]+/[0-9]+ Test: |\\[  SKIPPED \\] [^ ]+ \\(|\\[       OK \\] |skipped: )")
    foreach(line IN LISTS lines)
      if(line MATCHES "^[0-9]+/[0-9]+ Test: (.+)$")
        scfa_matched(test 1)
      elseif(line MATCHES "^.  SKIPPED . ([^ ]+) ")
        list(APPEND names "${CMAKE_MATCH_1}")
      elseif(line MATCHES "^.       OK . ([^ ]+) ")
        list(APPEND ran "${CMAKE_MATCH_1}")
      else()
        list(APPEND names "${test}")
      endif()
    endforeach()
    list(REMOVE_DUPLICATES names)
    list(REMOVE_ITEM names ${ran})
  endif()
  set(${out} "${names}" PARENT_SCOPE)
endfunction()

# The same for a program with GoogleTest that a check started by itself: <said> is what it said.
function(scfa_skipped_in out said)
  set(names "")
  string(REPLACE "]" "" said "${said}") # one alone would hold two elements of a list together
  string(REGEX MATCHALL "SKIPPED  [^ ;]+ [(]" lines "${said}")
  foreach(line IN LISTS lines)
    string(REGEX REPLACE "^SKIPPED  ([^ ]+) .*$" "\\1" name "${line}")
    list(APPEND names "${name}")
  endforeach()
  list(REMOVE_DUPLICATES names)
  set(${out} "${names}" PARENT_SCOPE)
endfunction()

# Sets <out> to those of <names...> that no row of <list>, the text of tests/may-skip.tsv, allows here. <systems> are the
# words that name this place ("all", "<system>-<processor>", "<system>"), as tools/testwatch/TestEnd.cpp builds them, and
# <github> is ON on a computer of GitHub. A row allows a skip unless its word is "elsewhere" and this is GitHub, where the
# test has to run; such a row forbids it here even beside an allowing one, as in TestEnd.cpp. A row with no reason, a
# wrong word or the system of another place allows nothing: tests/launch/SkipRules.cpp refuses such a row in the list.
function(scfa_skipped_without_reason out list systems github)
  set(left "")
  set(is_github OFF)
  if(github)
    set(is_github ON)
  endif()
  string(REGEX MATCHALL "[^\n]+" rows "\n${list}")
  foreach(name IN LISTS ARGN)
    set(known OFF)
    set(forbids OFF)
    foreach(row IN LISTS rows)
      string(REPLACE "\r" "" row "${row}") # a checkout with CR ends
      if(row MATCHES "^([^#\t][^\t]*)\t([^\t]+)\t([^\t]+)\t([^ \t].*)$")
        scfa_matched(pattern 1 row_system 2 row_when 3)
        string(REPLACE "." "[.]" pattern "${pattern}")
        string(REPLACE "*" ".*" pattern "${pattern}")
        if(NOT name MATCHES "^${pattern}$" OR NOT row_system IN_LIST systems)
          continue()
        endif()
        if(row_when STREQUAL "elsewhere" AND is_github)
          set(forbids ON)
        elseif(row_when STREQUAL "elsewhere" OR row_when STREQUAL "always" OR row_when STREQUAL "github"
          OR row_when STREQUAL "sometimes")
          set(known ON)
        endif()
      endif()
    endforeach()
    if(forbids OR NOT known)
      list(APPEND left "${name}")
    endif()
  endforeach()
  set(${out} "${left}" PARENT_SCOPE)
endfunction()
