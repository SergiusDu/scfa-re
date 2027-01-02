include("${CMAKE_CURRENT_LIST_DIR}/../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Fails when a file that a tool reads itself has another option than its rows (cmake/launch/tool-files.cmake), and when an
# option of a build tool came, changed or went without a new proof since the commit that the change starts
# from. The first job of a pull request runs it, before anything is built:
#
#   cmake [-DBASE=<commit>] -P cmake/launch/check-option-rows.cmake
#
# Without BASE it is the one before on GitHub, where a pull request is one commit on top of master, and else where this
# branch left upstream's master. Each side reads its own rows with its own reader (cmake/options/compare-rows.cmake).
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#the-proof-and-its-options
cmake_path(SET SCFA_ROOT NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..")
string(REGEX REPLACE "/$" "" SCFA_ROOT "${SCFA_ROOT}")
include("${CMAKE_CURRENT_LIST_DIR}/../base/git-variables.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/write.cmake")
set(SCFA_LOOK_AT_PAGES ON) # each file that a row names has to be there
include("${CMAKE_CURRENT_LIST_DIR}/../options/compare-rows.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/change.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/tool-files.cmake")

# Sets <out> to the facts of the rows of <commit>, and <known> to OFF when it has no reader that tells them.
function(_scfa_facts_of out known commit)
  set(folder "${SCFA_ROOT}/tmp/option-rows")
  set(${known} OFF PARENT_SCOPE)
  scfa_ask(there WHY "whether that commit tells the facts of its rows" ENDS 0
    COMMAND git ls-tree --name-only ${commit} cmake/options/compare-rows.cmake WORKING_DIRECTORY "${SCFA_ROOT}")
  if(there STREQUAL "")
    return()
  endif()
  if(EXISTS "${folder}")
    scfa_delete("${folder}" IN "${SCFA_ROOT}/tmp" WHY "a look that was broken off left it")
  endif()
  scfa_mark(failed "${folder}")
  if(failed)
    scfa_fault(file-stays FOUND "${folder} was not made: ${failed}" NEEDED "a folder for the rows of ${commit}"
      NEXT "Look for room on the disk")
  endif()
  scfa_run(WHY "the rows of that commit and their reader, in a folder of their own"
    COMMAND git archive --output "${folder}/rows.tar" ${commit} -- cmake/base cmake/settings cmake/options ":!cmake/options/pgo"
    WORKING_DIRECTORY "${SCFA_ROOT}")
  scfa_run(WHY "the same" COMMAND "${CMAKE_COMMAND}" -E tar xf "${folder}/rows.tar" WORKING_DIRECTORY "${folder}")
  # Its rows were judged when it went in. Here lies a part of its files only, so a page that a row names is not there.
  scfa_ask(facts WHY "the facts of its rows" ENDS 0
    COMMAND "${CMAKE_COMMAND}" -DSCFA_PLANTING=ON -DFACTS=ON -P cmake/options/compare-rows.cmake
    WORKING_DIRECTORY "${folder}")
  string(REGEX MATCHALL "[A-Z]+\\|[^\n]+" facts "${facts}")
  scfa_delete("${folder}" IN "${SCFA_ROOT}/tmp" WHY "the rows of that commit were read")
  set(${out} "${facts}" PARENT_SCOPE)
  set(${known} ON PARENT_SCOPE)
endfunction()

function(scfa_check_option_rows base)
  if(base STREQUAL "")
    if(DEFINED ENV{GITHUB_ACTIONS})
      set(base "HEAD^1")
    else()
      scfa_change_base(base)
    endif()
  endif()
  scfa_row_facts(now)
  list(LENGTH now count)
  _scfa_facts_of(before known "${base}")
  if(NOT known)
    message(STATUS "The rows of the options: ${count} facts. ${base} has no reader that tells them, so there is nothing to hold them against")
    return()
  endif()
  scfa_judge_facts("${before}" "${now}")
  list(LENGTH before many)
  message(STATUS "The rows of the options: ${count} facts, held against the ${many} of ${base}")
endfunction()

if(NOT DEFINED BASE)
  set(BASE "")
endif()
scfa_look_at_tool_files("${SCFA_ROOT}")
scfa_check_option_rows("${BASE}")
