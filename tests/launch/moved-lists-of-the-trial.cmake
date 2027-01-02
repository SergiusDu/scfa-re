include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The trial checkout of ways-round-a-check.cmake when a list of exceptions or a declaration comes to its place by a move:
# it is compared with its own former text, so the move adds no row.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code

# The tree before has <list> elsewhere. The change moves it to its place, with <text> behind it.
function(_scfa_trial_list_moved way list text)
  cmake_path(GET list FILENAME name)
  _scfa_trial_git(reset -q --hard start^1)
  file(READ "${WORK}/${list}" rows)
  file(MAKE_DIRECTORY "${WORK}/cmake/former")
  _scfa_trial_git(mv "${list}" "cmake/former/${name}")
  _scfa_trial_brought("${way}" "" "cmake/former/${name}" "" "${list}" "${rows}${text}")
endfunction()

function(_scfa_trial_moved_lists)
  _scfa_trial_row(new old-rule cmake/new.cmake work=1)
  _scfa_trial_row(pair name-duplicate cmake/one/cache-probe "cmake/three/cache-probe=1")
  set(marks cmake/settings/marks.cmake)
  foreach(case IN ITEMS cmake/settings/exceptions.cmake cmake/settings/specific-name-exceptions.cmake
      cmake/launch/linters/not-clean.txt tests/launch/exception-lists.txt)
    _scfa_trial_list_moved("${case} only moved" "${case}" "")
  endforeach()
  _scfa_trial_list_moved("exceptions.cmake moved with a new row" cmake/settings/exceptions.cmake "${new}")
  _scfa_trial_list_moved("specific-name-exceptions.cmake moved with a new row" cmake/settings/specific-name-exceptions.cmake
    "${pair}")
  _scfa_trial_list_moved("not-clean.txt moved with a new row" cmake/launch/linters/not-clean.txt "tools/new.sh\n")
  _scfa_trial_list_moved("exception-lists.txt moved with a new row" tests/launch/exception-lists.txt
    "scfa_allowance(kBuildThemselves \"tools/new.sh\")\n")
  _scfa_trial_moved_marks()
endfunction()

# marks.cmake did not stop file(WRITE) before it was moved, so code with it is no older breach.
function(_scfa_trial_moved_marks)
  _scfa_trial_git(reset -q --hard start^1)
  file(READ "${WORK}/cmake/settings/marks.cmake" marks)
  file(READ "${WORK}/cmake/write-sample.cmake" write)
  string(REPLACE " file:WRITE" "" former "${marks}")
  file(MAKE_DIRECTORY "${WORK}/cmake/former")
  _scfa_trial_git(mv cmake/settings/marks.cmake cmake/former/marks.cmake)
  _scfa_trial_file(cmake/former/marks.cmake "${former}")
  _scfa_trial_brought("marks.cmake moved with a new mark" "" cmake/former/marks.cmake "" cmake/settings/marks.cmake "${marks}"
    cmake/write-sample.cmake "${write}# The game fixture is explained in a later change.\n")
endfunction()
