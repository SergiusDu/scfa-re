include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# A test that was skipped is no test that has passed, and ctest and GoogleTest count it as one. After each ctest of a check and
# each program that it starts by itself: the names of the skipped ones, and whether tests/skipped.txt has their reason.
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

# Sets <out> to those of <names> that <list>, the text of tests/skipped.txt, does not have for <system>.
function(scfa_skipped_without_reason out list system)
  set(left "")
  string(REGEX MATCHALL "[^\n]+" rows "\n${list}")
  foreach(name IN LISTS ARGN)
    set(known OFF)
    foreach(row IN LISTS rows)
      if(row MATCHES "^([^#| ]+) +\\| +([^|]+) \\| +[^ ].*$")
        scfa_matched(pattern 1)
        scfa_matched(systems 2)
        string(REPLACE "." "[.]" pattern "${pattern}")
        string(REPLACE "*" ".*" pattern "${pattern}")
        string(REPLACE " " ";" systems "${systems}")
        if(name MATCHES "^${pattern}$" AND system IN_LIST systems)
          set(known ON)
          break()
        endif()
      endif()
    endforeach()
    if(NOT known)
      list(APPEND left "${name}")
    endif()
  endforeach()
  set(${out} "${left}" PARENT_SCOPE)
endfunction()
