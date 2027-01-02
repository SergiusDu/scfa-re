# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1009
#
# Which entries of GitHub's cache go (cmake/launch/github/replaced-cache-entries.cmake). ctest runs it as `cache_entries`:
#
#   cmake -DWORK=<a folder of its own> -P tests/launch/prove-replaced-entries-are-deleted.cmake
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#caches
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")

# What an earlier run left goes first, so that no list of it passes for one of this run.
cmake_path(GET WORK PARENT_PATH around)
scfa_delete("${WORK}" IN "${around}" WHY "a list of an earlier run would pass for one of this run")
scfa_mark(not_marked "${WORK}")
if(not_marked)
  scfa_fault(file-stays FOUND "${WORK} could not be marked: ${not_marked}" NEEDED "a folder that the next run may delete"
    NEXT "Look whether the folder of the tests can be written to")
endif()

# Starts the script on <entries>. <deleted> is the name of its list in WORK, and what is behind it are more words for it.
# Sets `text` to all that it printed and `end` to its end.
function(replaced_entries_of entries deleted)
  scfa_write("${WORK}/entries.txt" CONTENT "${entries}" WHY "it stands for what GitHub answers")
  scfa_ask(said WHY "which of these entries go" ENDS 0 1
    COMMAND "${CMAKE_COMMAND}" "-DENTRIES=${WORK}/entries.txt" "-DDELETE=${WORK}/${deleted}" ${ARGN}
      -P "${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/github/replaced-cache-entries.cmake" ERROR_VARIABLE told)
  set(text "${said}\n${told}" PARENT_SCOPE)
  set(end "${said_END}" PARENT_SCOPE)
endfunction()

function(expect_output from name) # stops unless the text has each one of the lines behind it
  foreach(part IN LISTS ARGN)
    string(FIND "${from}" "${part}" at)
    if(at LESS 0)
      scfa_fault(workflow-cache-keys FOUND "the ${name} does not say \"${part}\":\n${from}" NEEDED "that it says so"
        NEXT "Look at cmake/launch/github/replaced-cache-entries.cmake")
    endif()
  endforeach()
endfunction()

function(expect_list deleted expected) # stops unless the list in WORK has these lines and no others
  file(READ "${WORK}/${deleted}" there)
  if(NOT there STREQUAL expected)
    scfa_fault(workflow-cache-keys FOUND "it deletes\n${there}" NEEDED "that it deletes\n${expected}"
      NEXT "Look at NEWEST_OF of the rows in cmake/settings/github-cache-entries.cmake, and at the script that reads them")
  endif()
endfunction()

function(expect_end expected) # stops unless the script ended so
  if(NOT end EQUAL expected)
    scfa_fault(program-end FOUND "replaced-cache-entries.cmake ended with ${end}:\n${text}" NEEDED "the end ${expected}"
      NEXT "Cure what it says")
  endif()
endfunction()

replaced_entries_of("2026-12-28T05:45:00.10Z 1 60000000 replays-3841-b2825-n784
2026-12-29T01:38:00Z 2 154000000 replays-3841-b2825-n1993
2026-12-29T01:24:00Z 3 118000000 replays-3841-b2825-n1511
2026-12-28T06:05:00Z 4 61000000 replays-3841-b2827-n781
2026-12-27T01:00:00Z 5 61000000 replays-3835-b2825-n3000
2026-12-29T10:00:00Z 6 110000000 compiled-linux-x64-dev-23.1.0-100-1
2026-12-29T12:00:00Z 7 112000000 compiled-linux-x64-dev-23.1.0-102-1
2026-12-29T11:00:00Z 8 300000000 compiled-linux-x64-memory-23.1.0-101-1
2026-12-29T09:00:00Z 9 200000000 deps-aa
2026-12-20T09:00:00Z 10 200000000 deps-bb
2026-12-29T13:00:00Z 11 1000 client-size-linux-x64-aaaa
2026-12-29T13:10:00Z 12 1000 client-size-android-arm64-aaaa
2026-12-29T12:00:00Z 13 1000 client-size-linux-x64-bbbb
2026-12-29T12:00:00Z 14 1000 other-1
" delete.txt "-DSUMMARY=${WORK}/summary.md")
expect_end(0)
# The newest one of each replay range, job and platform stays; what cache-downloads.yml looks after is not touched.
expect_list(delete.txt
  "13 client-size-linux-x64-bbbb\n6 compiled-linux-x64-dev-23.1.0-100-1\n3 replays-3841-b2825-n1511\n1 replays-3841-b2825-n784\n")
expect_output("${text}" "output" "| replays- | 3 |" "| compiled-linux-x64-dev- | 1 | 107 | 140 |"
  "| compiled-linux-x64-memory- | 1 | 287 | 160 |" "::warning::other-1 has no row"
  "::warning::deps- holds 382 MB")
file(READ "${WORK}/summary.md" summary)
expect_output("${summary}" "summary" "| Entries | How many |" "MB of 10240 are used")
string(FIND "${text}" "have no room" at)
if(NOT at EQUAL -1)
  scfa_fault(workflow-cache-keys FOUND "it warns that there is no room:\n${text}" NEEDED "no such warning: there is enough"
    NEXT "Look at the sum in cmake/launch/github/replaced-cache-entries.cmake")
endif()

# New entries are there before the old ones go, at most as many MB as TWICE of the row says. No entry has to go here, and
# then the list has no line at all: the workflow would take an empty one for an entry without a number.
replaced_entries_of("2026-12-29T01:00:00Z 1 2900000000 replays-3841-b2825-n9
2026-12-29T01:00:00Z 2 2600000000 maps-3841-s9
2026-12-29T01:00:00Z 3 4700000000 deps-aa
" nothing-to-delete.txt)
expect_end(0)
expect_output("${text}" "output" "::warning::620 MB of new replays- have no room beside the 9728 MB in use"
  "| maps- | 1 | 2480 |")
expect_list(nothing-to-delete.txt "")

# GitHub gives the entries page by page. One that was saved between two pages moves the last of the first to the second:
# the same number twice is one entry, and the newest one stays.
replaced_entries_of("2026-12-29T01:38:00Z 2 154000000 replays-3841-b2825-n1993
2026-12-29T01:24:00Z 3 118000000 replays-3841-b2825-n1511
2026-12-29T01:38:00Z 2 154000000 replays-3841-b2825-n1993
" one-twice.txt)
expect_end(0)
expect_list(one-twice.txt "3 replays-3841-b2825-n1511\n")
expect_output("${text}" "output" "| replays- | 1 |")

# Right before a save, all go that the new one replaces, the newest of them too. The maps of the other version stay, the
# other kinds are judged as always, and an entry that has the very key already stays.
set(maps_of_two_versions "2026-12-29T01:00:00Z 1 1200000000 maps-3841-s900
2026-12-22T01:00:00Z 2 1100000000 maps-3841-s890
2026-12-25T01:00:00Z 3 1100000000 maps-3835-s700
2026-12-29T01:00:00Z 4 154000000 replays-3841-b2825-n1993
2026-12-28T01:00:00Z 5 118000000 replays-3841-b2825-n1511
")
replaced_entries_of("${maps_of_two_versions}" before-a-save.txt -DKEY_ABOUT_TO_BE_SAVED=maps-3841-s905)
expect_end(0)
expect_list(before-a-save.txt "1 maps-3841-s900\n5 replays-3841-b2825-n1511\n2 maps-3841-s890\n")
expect_output("${text}" "output" "| maps- | 1 | 1050 |")
replaced_entries_of("${maps_of_two_versions}" saved-already.txt -DKEY_ABOUT_TO_BE_SAVED=maps-3841-s890)
expect_end(0)
expect_list(saved-already.txt "1 maps-3841-s900\n5 replays-3841-b2825-n1511\n")
expect_output("${text}" "output" "| maps- | 2 |")

# A key that replaces nothing, or of which no row knows, stops it: the caller has named another one than it saves.
foreach(key IN ITEMS deps-cc other-2)
  replaced_entries_of("${maps_of_two_versions}" of-no-row.txt -DKEY_ABOUT_TO_BE_SAVED=${key})
  expect_end(1)
  expect_output("${text}" "output" "no row says what ${key} will replace")
endforeach()

# So a list that is there already stops it, and stays as it is.
replaced_entries_of("2026-12-29T01:00:00Z 3 2700000000 deps-aa\n" delete.txt)
expect_end(1)
expect_output("${text}" "output" "is there already, and no entry has to go")

# A line that nobody can read stops it: nothing is deleted by half a list.
replaced_entries_of("<html>\n" none.txt)
expect_end(1)
expect_output("${text}" "output" "this is no entry of the cache: <html>")
if(EXISTS "${WORK}/none.txt")
  scfa_fault(file-stays FOUND "it wrote a list out of entries that it cannot read" NEEDED "no list at all"
    NEXT "Look at the first loop in cmake/launch/github/replaced-cache-entries.cmake")
endif()
