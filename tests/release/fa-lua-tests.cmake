# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# The refresh of our changes to FAF's Lua (tools/fa-lua/refresh.cmake) on a small made-up clone: patches of our own,
# changes that clash, and pull requests that a branch has already. https://github.com/Draiget/scfa-re/issues/940
#
#   cmake -P tests/release/fa-lua-tests.cmake
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests

include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
find_program(GIT git REQUIRED)
cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH _root)
cmake_path(GET _root PARENT_PATH _root)
set(_work "${_root}/tmp/fa-lua/tests")
set(_fa "${_work}/fa")
set(_in "${_work}/fa-lua")
set(_path lua/ui/game/panel.lua)
scfa_mark(mark_failed "${_work}")
if(mark_failed)
  scfa_fault(file-stays FOUND "${_work} could not be marked: ${mark_failed}"
    NEEDED "a folder that the next run may delete from"
    NEXT "Look whether the folder of the test can be written to")
endif()
scfa_delete("${_fa}" IN "${_work}" WHY "a clone of an earlier run would count for this one")
scfa_delete("${_in}" IN "${_work}" WHY "sources of an earlier run would count for this one")
file(MAKE_DIRECTORY "${_fa}/lua/ui/game" "${_in}/patches")

# Sets _answer to what git prints about the made-up clone.
function(run_git)
  scfa_ask(_text WHY "what git says about the made-up clone"
    EACH_END_BECAUSE "a git command that does not stand is told below with its error"
    COMMAND "${GIT}" -C "${_fa}" -c user.name=test -c user.email=test@example.invalid
      -c commit.gpgsign=false -c core.autocrlf=false -c core.hooksPath=/dev/null ${ARGV} ERROR_VARIABLE _error)
  set(_rc "${_text_END}")
  if(NOT _rc EQUAL 0)
    scfa_fault(program-end FOUND "git ${ARGV}: ${_error}"
      NEEDED "the git command standing on the made-up clone"
      NEXT "Cure what git says")
  endif()
  set(_answer "${_text}" PARENT_SCOPE)
endfunction()

# Writes the file: thirty lines, of which each `<number> <text>` in ARGN replaces one.
function(write_panel)
  set(_text "")
  foreach(_line RANGE 1 30)
    set(_words "line ${_line}")
    foreach(_change IN LISTS ARGN)
      if(_change MATCHES "^${_line} (.+)$")
        set(_words "line ${_line} ${CMAKE_MATCH_1}")
      endif()
    endforeach()
    string(APPEND _text "${_words}\n")
  endforeach()
  scfa_write("${_fa}/${_path}" CONTENT "${_text}" WHY "a file of the made-up clone, thirty lines")
endfunction()

# Sets <out> to a commit <title> on top of <parent>, "" for the first one, with the file as write_panel makes it.
function(commit_panel out title parent)
  write_panel(${ARGN})
  run_git(add -A)
  run_git(write-tree)
  if(parent)
    run_git(commit-tree "${_answer}" -p "${parent}" -m "${title}")
  else()
    run_git(commit-tree "${_answer}" -m "${title}")
  endif()
  set(${out} "${_answer}" PARENT_SCOPE)
endfunction()

# Writes the patch <name>, which makes the first commit's file into one with these lines.
function(write_patch name)
  run_git(read-tree "${_base}")
  write_panel(${ARGN})
  run_git(diff)
  scfa_write("${_in}/patches/${name}.patch" WHY "the patch of the made-up clone"
    CONTENT "# base: ${_base}\n${_answer}\n")
endfunction()

# Runs the refresh with this sources.txt. Sets _rc, _said, and _made to the lines of the manifest, which _list has as one
# text with a line end between them.
function(refresh sources)
  scfa_write("${_in}/sources.txt" CONTENT "${sources}" WHY "the sources that the refresh of the test is given")
  scfa_ask(_text WHY "whether the refresh of the made-up clone stands"
    EACH_END_BECAUSE "the status and the words are looked at by check below"
    COMMAND "${CMAKE_COMMAND}" "-DFA=${_fa}" "-DIN=${_in}" -DFETCH=OFF ${ARGN}
      -P "${CMAKE_CURRENT_LIST_DIR}/../../tools/fa-lua/refresh.cmake" ERROR_VARIABLE _error)
  set(_status "${_text_END}")
  set(_lines "")
  if(EXISTS "${_in}/manifest.txt")
    file(STRINGS "${_in}/manifest.txt" _lines REGEX "^[^#]")
  endif()
  set(_rc "${_status}" PARENT_SCOPE)
  string(REGEX REPLACE "[ \n]+" " " _text "${_text}${_error}") # CMake breaks the lines of an error
  set(_said "${_text}" PARENT_SCOPE)
  set(_made "${_lines}" PARENT_SCOPE)
  string(REPLACE ";" "\n" _lines "${_lines}")
  set(_list "${_lines}" PARENT_SCOPE)
endfunction()

# check(<what> <a condition, as if() takes it>)
function(check what)
  if(${ARGN})
    message(STATUS "${what}: ok")
  else()
    scfa_fault(test-inputs FOUND "${what}: it ended with ${_rc}, said\n${_said}\nand made\n${_list}"
      NEEDED "${what}"
      NEXT "Look at what the refresh said and made")
  endif()
endfunction()

run_git(init -q)
commit_panel(_base "base" "")
# The branch that most people play is an older release, whose file is different near its end.
commit_panel(_released "release" "" "28 release")
foreach(_branch IN ITEMS deploy/fafbeta deploy/fafdevelop develop)
  run_git(update-ref "refs/remotes/origin/${_branch}" "${_base}")
endforeach()
run_git(update-ref refs/remotes/origin/deploy/faf "${_released}")

write_patch(faster "3 faster")
refresh("patch:faster # a comment\n")
list(LENGTH _made _count)
check("a patch goes into every branch" _rc EQUAL 0 AND _count EQUAL 2)
foreach(_line IN LISTS _made)
  string(REPLACE " " ";" _line "${_line}")
  list(GET _line 0 _digest)
  list(GET _line 1 _of)
  list(GET _line 2 _entry)
  list(GET _line 3 _sources)
  list(GET _line 4 _branches)
  file(READ "${_in}/${_entry}" _panel)
  check("${_branches}: the replacement has the change" _of STREQUAL "/${_path}" AND _sources STREQUAL "local:faster"
    AND _panel MATCHES "\nline 3 faster\n")
  if(_branches STREQUAL "deploy/faf")
    check("its own lines stay" _panel MATCHES "\nline 28 release\n")
    write_panel("28 release")
    file(SHA256 "${_fa}/${_path}" _theirs)
    check("it is for the file that FAF has there" _digest STREQUAL _theirs)
  else()
    check("branches with the same file share one" _branches STREQUAL "deploy/fafbeta,deploy/fafdevelop,develop")
  endif()
endforeach()
refresh("patch:faster\n" -DWITHOUT=patch:faster)
check("a source can be left out" _rc EQUAL 0 AND NOT _made)

write_patch(clash "28 ours")
refresh("patch:clash\n")
check("a change that clashes is left out of that branch" _rc EQUAL 3
  AND _said MATCHES "CONFLICT deploy/faf: local:clash" AND _list MATCHES " deploy/fafbeta,deploy/fafdevelop,develop$"
  AND NOT _list MATCHES "\n")

# Pull request 7 changes line 5. FAF merged it into develop as one commit, and changed the line again after.
commit_panel(_pull "pull request" "${_base}" "5 pull")
run_git(update-ref refs/fa-lua/pr/7 "${_pull}")
commit_panel(_merged "Do the thing (#7)" "${_base}" "5 pull")
commit_panel(_later "Change it again" "${_merged}" "5 later")
run_git(update-ref refs/remotes/origin/develop "${_later}")
refresh("7\n")
check("a pull request that a branch has is not merged again" _rc EQUAL 0 AND _list MATCHES " deploy/faf(\n|$)"
  AND NOT _list MATCHES "[ ,]develop(\n|$)")

scfa_write("${_in}/patches/bad.patch" WHY "a patch without its base commit" CONTENT "diff --git a/x b/x\n")
refresh("patch:bad\n")
check("a patch has to name its commit" _rc EQUAL 1 AND _said MATCHES "the first line must be")
file(READ "${_in}/patches/faster.patch" _patch)
string(REPLACE "${_path}" "lua/sim/unit.lua" _patch "${_patch}")
scfa_write("${_in}/patches/sim.patch" CONTENT "${_patch}" WHY "a patch of a file that the simulation loads")
refresh("patch:sim\n")
check("nothing that the simulation loads" _rc EQUAL 1 AND _said MATCHES "only interface Lua")
file(GLOB _left "${_root}/tmp/fa-lua/refresh-*")
check("it leaves no files behind" NOT _left)
scfa_delete("${_work}" IN "${_root}/tmp/fa-lua" WHY "the test is over")
