# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Reads each manual that a row of cmake/settings names, in the release that tools.cmake pins, and fails when a page or its
# section is not there. A raise moves every link, so it is run after one, before the pull request:
#
#   cmake -DFOLDER=<an empty folder> -P cmake/options/check-manuals.cmake     needs a network and curl
#
# No build and no workflow runs it: a page of another server that is away for a minute says nothing about a change.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#a-row
include("${CMAKE_CURRENT_LIST_DIR}/../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/pages.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/network.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/write.cmake")

# Sets <address> to the page of <link>, as scfa_manual_link gives it, <fetch> to where its text is, <word> to what it has to have.
function(_scfa_page_to_read address fetch word link)
  string(REGEX MATCH "^\\[`?([^]`]+)`?\\]\\((.+)\\)$" all "${link}")
  set(section "${CMAKE_MATCH_1}")
  string(REGEX REPLACE "#.*$" "" page "${CMAKE_MATCH_2}")
  set(from "${page}")
  set(needs "${section}")
  if(page MATCHES "^https://github.com/[^/]+/[^/]+/blob/") # a source file: the word stands in it
    string(REPLACE "/blob/" "/raw/" from "${page}")
  else() # a section of a page has a name of its own
    set(needs "[ ](id|name)=\"?(user-content-)?${section}[\"> ]")
  endif()
  set(${address} "${page}" PARENT_SCOPE)
  set(${fetch} "${from}" PARENT_SCOPE)
  set(${word} "${needs}" PARENT_SCOPE)
endfunction()

# Sets <wrong> to a line for each manual of a row that is not there. <folder> takes the pages.
function(scfa_wrong_manuals wrong count folder)
  get_property(rows GLOBAL PROPERTY SCFA_ROWS)
  get_property(without GLOBAL PROPERTY SCFA_NO_USES)
  set(asked "")
  foreach(row IN LISTS rows without)
    get_property(manuals GLOBAL PROPERTY "SCFA_SETTING_${row}_MANUAL")
    foreach(manual IN LISTS manuals)
      list(APPEND asked "${row} ${manual}")
    endforeach()
  endforeach()
  set(calls "")
  set(fetched "")
  foreach(one IN LISTS asked)
    string(REGEX REPLACE "^[^ ]+ " "" manual "${one}")
    scfa_manual_link(link "${manual}")
    _scfa_page_to_read(page from word "${link}")
    string(SHA256 name "${from}")
    if(NOT name IN_LIST fetched)
      list(APPEND fetched "${name}")
      string(APPEND calls "url = \"${from}\"\noutput = \"${folder}/${name}\"\n")
    endif()
  endforeach()
  # a file, as Windows starts no program with that many words
  scfa_write("${folder}/pages.txt" CONTENT "${calls}" WHY "curl reads which pages to fetch")
  scfa_silence(silence)
  scfa_ask(ended WHY "the manuals that the rows name"
    EACH_END_BECAUSE "one page that is away gives curl an end of its own, and each page that did not come is named below"
    COMMAND curl --silent --show-error --fail --location --compressed --parallel --retry 3 --speed-limit 1
      --speed-time ${silence} --config "${folder}/pages.txt" ERROR_QUIET)
  set(lines "")
  foreach(one IN LISTS asked)
    string(REGEX REPLACE " .*$" "" row "${one}")
    string(REGEX REPLACE "^[^ ]+ " "" manual "${one}")
    scfa_manual_link(link "${manual}")
    _scfa_page_to_read(page from word "${link}")
    string(SHA256 name "${from}")
    if(NOT EXISTS "${folder}/${name}")
      list(APPEND lines "${row}: ${page} did not come")
      continue()
    endif()
    file(READ "${folder}/${name}" text)
    if(from STREQUAL page)
      string(REGEX MATCH "${word}" found "${text}")
    else()
      string(FIND "${text}" "${word}" found)
      string(REPLACE "-1" "" found "${found}")
    endif()
    if(found STREQUAL "")
      list(APPEND lines "${row}: ${page} has no ${manual}")
    endif()
  endforeach()
  list(LENGTH asked many)
  set(${count} "${many}" PARENT_SCOPE)
  set(${wrong} "${lines}" PARENT_SCOPE)
endfunction()

function(scfa_check_manuals folder)
  if(NOT IS_DIRECTORY "${folder}")
    scfa_fault(option-row FOUND "FOLDER names no folder" NEEDED "an empty folder for the pages" NEXT "Make one, and name it")
  endif()
  scfa_wrong_manuals(wrong count "${folder}")
  if(wrong)
    foreach(line IN LISTS wrong)
      message(STATUS "${line}")
    endforeach()
    list(LENGTH wrong many)
    scfa_fault(option-row FOUND "${many} of the ${count} manuals that the rows name are not there, see above"
      NEEDED "the page and section of the pinned release" NEXT "Look where the maker describes the option now")
  endif()
  message(STATUS "Each of the ${count} manuals that the rows name has its page and its section")
endfunction()

if(CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
  scfa_check_manuals("${FOLDER}")
endif()
