include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Selects the Git history shared by release notes and the FAF draft.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/long-lists.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")

# Sets <out> to what `git <the words after it>` answers.
function(ask_git out)
  set(rest ${ARGN})
  scfa_take_part(part rest)
  if(rest)
    scfa_fault(program-end FOUND "the git arguments exceed one invocation"
      NEEDED "a complete Git query for one release" NEXT "Use shorter paths or names in the query")
  endif()
  scfa_ask(answer WHY "read the release revision and tags" ENDS 0 COMMAND git ${part} WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
  set(${out} "${answer}" PARENT_SCOPE)
endfunction()

# Sets <out> to the releases that <commit> has behind it, without the nightlies, the newest first.
function(releases_before out commit)
  ask_git(tags tag --merged "${commit}" --sort=-creatordate)
  string(REPLACE "\n" ";" tags "${tags}")
  list(FILTER tags INCLUDE REGEX "^[0-9][0-9][0-9][0-9]\\.[0-9][0-9]\\.[0-9][0-9][0-9]+$")
  set(${out} "${tags}" PARENT_SCOPE)
endfunction()

# Has Git write the commits since <previous>, or all when that is empty, up to <commit> into <file>, oldest first, for
# ReadLog of check/Notes.h. A file, as CMake keeps no zero in a variable and may take the text for another encoding.
function(read_log file previous commit)
  set(range "${commit}")
  if(NOT previous STREQUAL "")
    set(range "${previous}..${commit}")
  endif()
  set(paths "")
  if(ARGC GREATER 3)
    set(paths "${ARGV3}")
  endif()
  scfa_run(WHY "write the exact release history for the notes" COMMAND git log --no-merges --reverse --encoding=UTF-8
    "--format=%x00%h%x01%s%x01%B%x01" ${paths} "${range}" -- WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" OUTPUT_FILE "${file}")
  scfa_made("${file}")
endfunction()
