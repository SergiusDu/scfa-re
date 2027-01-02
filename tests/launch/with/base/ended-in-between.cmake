include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/988
#
# The states in which a line with `with`, or `clean`, leaves the folder when it is ended in between: a person closes the
# window, or the computer goes off. The parts ended-* of tests/launch/with.cmake ask what the next line does then.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
include("${CMAKE_CURRENT_LIST_DIR}/../../../../cmake/base/rows/owners.cmake")

# From here on git refuses to change the reference <...>, on every system, so a command ends at that step and leaves
# what a killed one leaves. "" lets all through again.
function(end_at)
  set(hook "${CHECKOUT}/.git/hooks/reference-transaction")
  delete("${hook}")
  if(ARGN)
    write("${hook}" "#!/bin/sh\ntest \"$1\" = prepared || exit 0\nif grep -q '${ARGN}'; then exit 1; fi\n")
    file(CHMOD "${hook}" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
  endif()
endfunction()

# Each of these leaves the folder as a line does that is ended at that point.
function(leave_before step)
  delete("${TRIAL}")
  end_at("refs/worktree/${step}")
  scfa(test dev with 1)
  end_at()
  expect("ended before ${step}" 1 "!INNER")
  there_is("the folder is there" ON "${TRIAL}/.git")
endfunction()
function(mark_unfinished)
  git(commit "${TRIAL}" rev-parse HEAD)
  git(_ "${CHECKOUT}" update-ref refs/worktree/scfa-unfinished "${commit}")
endfunction()
# git has no list of the files yet, holds the lock of that list, and one file is not whole.
function(leave_half_written)
  scfa(test dev with 1)
  git(list "${TRIAL}" rev-parse --path-format=absolute --git-path index)
  move("${list}" "${list}.lock")
  delete("${TRIAL}/cmake/launch/scfa.cmake")
  write("${TRIAL}/a" "of")
  mark_unfinished()
endfunction()
# The same with the line ends that git writes on Windows, one of them cut in the middle.
function(leave_half_written_on_windows)
  git(_ "${CHECKOUT}" config core.autocrlf true)
  leave_half_written()
  set(end "\r\n")
  if(CMAKE_HOST_WIN32)
    set(end "\n") # file(WRITE) makes it \r\n there by itself
  endif()
  write("${TRIAL}/b" "one${end}two\r")
endfunction()
# git has noted nothing yet but where the folder is, and keeps it locked.
function(leave_empty)
  leave_before(scfa-master)
  git(noted "${TRIAL}" rev-parse --absolute-git-dir)
  write("${noted}/locked" "initializing\n")
  delete("${noted}/HEAD")
endfunction()
# git was ended before it wrote the link, and while it held the lock of a reference.
function(leave_without_link)
  leave_before(scfa-master)
  delete("${TRIAL}/.git") # git hides it on Windows, and a hidden file takes no new text
  write("${TRIAL}/.git" "")
  write("${CHECKOUT}/.git/refs/worktree/scfa-unfinished.lock" "")
endfunction()
# The folder is gone, and git still knows of it.
function(leave_only_the_note)
  scfa(test dev with 1)
  mark_unfinished()
  delete("${TRIAL}")
endfunction()
function(leave_half_deleted)
  scfa(test dev with 1)
  mark_unfinished()
  delete("${TRIAL}/a")
  delete("${TRIAL}/cmake")
endfunction()

# Asks for each of the states <...>, a function above with its arguments, whether `with` and `clean` go on from there.
function(goes_on)
  foreach(state IN LISTS ARGN)
    separate_arguments(call UNIX_COMMAND "${state}")
    list(POP_FRONT call name)
    scfa_allow_dispatch("${CMAKE_CURRENT_FUNCTION_LIST_FILE}" "${name}")
    cmake_language(CALL ${name} ${call})
    scfa(test dev with 1)
    expect("`with` goes on after ${state}" 0 "INNER" "a=of 1 with=1")
    git(status "${TRIAL}" status --porcelain)
    same("and the folder is whole" "${status}" "")
    scfa_allow_dispatch("${CMAKE_CURRENT_FUNCTION_LIST_FILE}" "${name}")
    cmake_language(CALL ${name} ${call})
    scfa(clean)
    expect("`clean` goes on after ${state}" 0 "my [a] checkout-with")
    there_is("and the folder is gone" OFF "${TRIAL}")
    git(noted "${CHECKOUT}" worktree list --porcelain)
    git(mark "${CHECKOUT}" for-each-ref refs/worktree)
    string(REGEX MATCHALL "worktree [^\n]*" noted "${noted}")
    list(LENGTH noted count)
    same("git knows nothing of it" "${count} ${mark}" "1 ")
    git(_ "${CHECKOUT}" config core.autocrlf false)
  endforeach()
endfunction()
