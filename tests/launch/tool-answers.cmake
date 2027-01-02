include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Rows of tools that nobody has, and the answers of servers to them: for tool-updates.cmake and tool-report.cmake beside
# it, which say what the job of each night makes of them. Nothing here asks a network.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/tools/raise.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/tools/advisories.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/tools/updates.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/tools/tool-of.cmake")

string(REPEAT "a" 40 OF_THE_TAG)
string(REPEAT "1" 64 digest)
string(REPEAT "2" 64 new_digest)
set(rows "
scfa_library(first RELEASE 1.0
  FREE \"drawing alone\"
  NEWEST github:One/first
  URL any https://github.com/One/first/releases/download/v<release>/first-<release>.tar.gz
  SHA256 any ${digest})
scfa_library(second RELEASE 2.0
  PROOF \"recorded games\"
  NEWEST pypi:second
  JUDGED CVE-2,CVE-3 \"we never call it\"
  URL any https://files.org/20250101/second-20250101.zip
  SHA256 any ${digest})

# A text between the rows.
scfa_library(third RELEASE 3.0
  FREE \"drawing alone\"
  HELD \"waits for the mirror\"
  UNASKED \"OSV has none of its kind\"
  SHA256 any ${digest})
")

function(has what text part)
  string(FIND "${text}" "${part}" at)
  if(at EQUAL -1)
    scfa_fault(test-part FOUND "${what} lacks \"${part}\" in\n${text}"
      NEEDED "the expected part of the tool answer" NEXT "Read the tool report and the expected answer")
  endif()
endfunction()

function(lacks what text part)
  string(FIND "${text}" "${part}" at)
  if(NOT at EQUAL -1)
    scfa_fault(test-part FOUND "${what} still has \"${part}\" in\n${text}"
      NEEDED "the tool answer without that part" NEXT "Read the tool report and the expected answer")
  endif()
endfunction()

function(_scfa_commit_of out repository tag)
  set(${out} "${OF_THE_TAG}" PARENT_SCOPE)
  if(COMMIT_SILENT)
    set(${out} "" PARENT_SCOPE)
  endif()
endfunction()
function(_scfa_ask_osv out path question)
  if(path STREQUAL "querybatch")
    set(${out} "${ANSWER}" PARENT_SCOPE)
    if(COMMIT_SILENT)
      return()
    endif()
    # A project on GitHub by its commit and by both spellings of its name: OSV finds other ids by each.
    has("the questions" "${question}" "{\"commit\":\"${OF_THE_TAG}\"},\
{\"package\":{\"ecosystem\":\"GIT\",\"name\":\"github.com/One/first\"},\"version\":\"v1.0\"},\
{\"package\":{\"ecosystem\":\"GIT\",\"name\":\"github.com/one/first\"},\"version\":\"v1.0\"},\
{\"package\":{\"ecosystem\":\"PyPI\",\"name\":\"second\"}")
  else()
    set(${out} "${ABOUT}" PARENT_SCOPE)
  endif()
endfunction()
set(ABOUT [[{"details":"Bad <img src=x> @somebody | [a](http://x.y) `z`","affected":[{"database_specific":{"fixed":"0.9.1"}},{"fixed": "1.2.0"},{"fixed": "1.1.4"}]}]])

function(_scfa_release_has out repository tag commit)
  set(${out} OFF PARENT_SCOPE)
  if("${repository} ${tag} ${commit}" STREQUAL "One/first v1.0 ${REPAIR}")
    set(${out} ON PARENT_SCOPE)
  endif()
endfunction()
# The answers to the two old releases, and then to: the commit of the first row, both of its names, the second row.
function(answers)
  set(results "{\"vulns\":[{\"id\":\"CVE-old\"}]},{\"vulns\":[{\"id\":\"CVE-old\"}]}")
  foreach(ids IN LISTS ARGN)
    string(REGEX REPLACE "([^,]+)" "{\"id\":\"\\1\"}" ids "${ids}")
    string(REPLACE "{\"id\":\"-\"}" "" ids "${ids}")
    string(APPEND results ",{\"vulns\":[${ids}]}")
  endforeach()
  set(ANSWER "{\"results\":[${results}]}" PARENT_SCOPE)
endfunction()

function(look)
  scfa_find_advisories(report notes silent gone tool ${names})
  set(todo "${report}")
  string(APPEND report "${notes}")
  foreach(result IN ITEMS report todo silent gone)
    set(${result} "${${result}}" PARENT_SCOPE)
  endforeach()
endfunction()
