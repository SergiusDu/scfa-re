# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1009
#
# Which entries of GitHub's cache a newer one replaced, for .github/workflows/cache-entries.yml:
#
#   cmake -DENTRIES=<file> -DDELETE=<file> [-DSUMMARY=<file>] [-DKEY_ABOUT_TO_BE_SAVED=<key>]
#     -P cmake/launch/github/replaced-cache-entries.cmake
#
# ENTRIES has a line for each entry of master: `<created> <id> <bytes> <key>`. It writes those to delete into DELETE,
# `<id> <key>`, and deletes nothing itself. KEY_ABOUT_TO_BE_SAVED takes the place of the entries that it will replace
# before it is there: all of them go but one that has that very key. It prints how much each kind of
# cmake/settings/github-cache-entries.cmake holds, behind SUMMARY too, and warns of a kind that is larger than its row
# says, or that has none, and when what lies there twice while a new entry replaces an old one has no room.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#caches

include("${CMAKE_CURRENT_LIST_DIR}/../../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/text/value-of.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/append-to-step-summary.cmake")

set(kinds "")
# One row of the table: its answers go to the variables of this file that end with the name of the kind.
function(scfa_cache_kind kind)
  cmake_parse_arguments(PARSE_ARGV 1 row "" "MOST;NEWEST_OF;TWICE" "WRITER")
  scfa_value_of(newest_of row_NEWEST_OF)
  scfa_value_of(twice row_TWICE)
  set(kinds ${kinds} "${kind}" PARENT_SCOPE)
  set("most_${kind}" "${row_MOST}" PARENT_SCOPE)
  set("newest_of_${kind}" "${newest_of}" PARENT_SCOPE)
  set("twice_${kind}" "${twice}" PARENT_SCOPE)
  set("bytes_${kind}" 0 PARENT_SCOPE)
  set("count_${kind}" 0 PARENT_SCOPE)
endfunction()
include("${CMAKE_CURRENT_LIST_DIR}/../../settings/github-cache-entries.cmake")

# Sets <kind> to that of <key> and <group> to what a newer entry has in common with it, each to "" when there is none.
function(kind_and_group_of key kind group)
  set(found "")
  set(match "")
  foreach(known IN LISTS kinds)
    string(FIND "${key}" "${known}" at)
    if(at EQUAL 0)
      set(found "${known}")
      if(NOT newest_of_${known} STREQUAL "" AND key MATCHES "${newest_of_${known}}")
        set(match "${CMAKE_MATCH_0}")
      endif()
    endif()
  endforeach()
  set(${kind} "${found}" PARENT_SCOPE)
  set(${group} "${match}" PARENT_SCOPE)
endfunction()

scfa_value_of(key_about_to_be_saved KEY_ABOUT_TO_BE_SAVED)
if(NOT key_about_to_be_saved STREQUAL "")
  kind_and_group_of("${key_about_to_be_saved}" kind group)
  if(group STREQUAL "")
    scfa_fault(program-end FOUND "no row says what ${key_about_to_be_saved} will replace"
      NEEDED "a key that NEWEST_OF of its row in cmake/settings/github-cache-entries.cmake matches"
      NEXT "Write key-about-to-be-saved as the key of the save behind it")
  endif()
  set("seen_${group}" TRUE)
endif()

file(STRINGS "${ENTRIES}" entries)
list(REMOVE_DUPLICATES entries) # GitHub can name one twice, and it would pass for its own older one
list(SORT entries COMPARE STRING ORDER DESCENDING) # by the time in front: the newest one of its kind comes first
set(delete "")
set(warnings "")
set(all 0)
foreach(entry IN LISTS entries)
  if(NOT entry MATCHES "^([0-9TZ:.+-]+) ([0-9]+) ([0-9]+) ([A-Za-z0-9._-]+)$")
    scfa_fault(program-end FOUND "this is no entry of the cache: ${entry}" NEEDED "a line `<created> <id> <bytes> <key>`"
      NEXT "Look at what .github/actions/replaced-entries asks of GitHub, and what came")
  endif()
  set(id "${CMAKE_MATCH_2}")
  set(bytes "${CMAKE_MATCH_3}")
  set(key "${CMAKE_MATCH_4}")
  kind_and_group_of("${key}" kind group)
  if(kind STREQUAL "")
    list(APPEND warnings "${key} has no row in cmake/settings/github-cache-entries.cmake")
    math(EXPR all "${all} + ${bytes}")
    continue()
  endif()
  if(NOT group STREQUAL "" AND NOT key STREQUAL key_about_to_be_saved)
    if(DEFINED "seen_${group}")
      string(APPEND delete "${id} ${key}\n")
      continue()
    endif()
    set("seen_${group}" TRUE)
  endif()
  math(EXPR all "${all} + ${bytes}")
  math(EXPR bytes_${kind} "${bytes_${kind}} + ${bytes}")
  math(EXPR count_${kind} "${count_${kind}} + 1")
endforeach()
if(NOT delete STREQUAL "")
  scfa_write("${DELETE}" CONTENT "${delete}" WHY "the workflow deletes these entries, one line after the other")
elseif(EXISTS "${DELETE}")
  scfa_fault(file-stays FOUND "${DELETE} is there already, and no entry has to go" NEEDED "a new file for the list"
    NEXT "Name one that is not there with -DDELETE=<file>")
else()
  file(TOUCH "${DELETE}") # without a line: scfa_write would leave an empty one, which the workflow takes for an entry
endif()

set(table "| Entries | How many | MB | At most |\n|---|---|---|---|\n")
set(largest 0)
set(largest_kind entries)
foreach(kind IN LISTS kinds)
  math(EXPR megabytes "(${bytes_${kind}} + 1048575) / 1048576")
  string(APPEND table "| ${kind} | ${count_${kind}} | ${megabytes} | ${most_${kind}} |\n")
  set(twice "${megabytes}")
  if(NOT twice_${kind} STREQUAL "" AND twice GREATER twice_${kind})
    set(twice "${twice_${kind}}")
  endif()
  if(NOT newest_of_${kind} STREQUAL "" AND twice GREATER largest)
    set(largest ${twice})
    set(largest_kind "${kind}")
  endif()
  if(megabytes GREATER most_${kind})
    list(APPEND warnings
      "${kind} holds ${megabytes} MB, and its row in cmake/settings/github-cache-entries.cmake says ${most_${kind}}")
  endif()
endforeach()
math(EXPR megabytes "(${all} + 1048575) / 1048576")
math(EXPR most "10240 - ${largest}")
string(APPEND table "\n${megabytes} MB of 10240 are used.\n")
if(megabytes GREATER most) # new entries are there before the old ones go
  list(APPEND warnings
    "${largest} MB of new ${largest_kind} have no room beside the ${megabytes} MB in use, old ones among them")
endif()
message(NOTICE "${table}")
if(SUMMARY)
  scfa_append_to_step_summary("${SUMMARY}" "${table}")
endif()
foreach(warning IN LISTS warnings)
  message(NOTICE "::warning::${warning}")
endforeach()
