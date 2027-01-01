include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The names in the trial checkout of ways-round-a-check.cmake whose files move: an excused pair of names stays excused
# when all files of a name move together, and any other change of the pair is refused.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code

# Moves files of the trial checkout to <place>: a folder, or the new name of one file.
function(_scfa_trial_move place)
  file(MAKE_DIRECTORY "${WORK}/cmake/four" "${WORK}/cmake/six")
  _scfa_trial_git(mv ${ARGN} "${place}")
endfunction()

# The pair one/cache-probe and two/cache-probe is excused in the base, with a row that names both files.
function(_scfa_trial_moved_names)
  _scfa_trial_row(moved_second name-duplicate cmake/one/cache-probe "cmake/six/cache-probe=1")
  _scfa_trial_row(moved_first name-duplicate cmake/four/cache-probe "cmake/two/cache-probe=1")
  _scfa_trial_row(third name-duplicate cmake/one/cache-probe "cmake/three/cache-probe=1")
  _scfa_trial_row(moved_signs name-duplicate cmake/one/odd=100% "cmake/six/odd%3D100%25=1")
  _scfa_trial_row(moved_neighbours name-neighbour-prefix cmake/four/walk "cmake/four/walk-far=1")

  _scfa_trial_move(cmake/six cmake/two/cache-probe.cmake cmake/two/cache-probe.txt)
  _scfa_trial_lists("" "${moved_second}" "" "" "" "")
  _scfa_trial_answer("the second file of a pair of names moved")
  _scfa_trial_move(cmake/four cmake/one/cache-probe.cmake)
  _scfa_trial_lists("" "${moved_first}" "" "" "" "")
  _scfa_trial_answer("the first file of a pair of names moved")
  _scfa_trial_move(cmake/four cmake/one/cache-probe.cmake)
  _scfa_trial_file(cmake/four/cache-probe.awk "a new file of the moved name, which is sorted before it\n")
  _scfa_trial_lists("" "${moved_first}" "" "" "" "")
  _scfa_trial_answer("a moved name gets another file")
  _scfa_trial_move(cmake/six "cmake/two/odd=100%.cmake")
  _scfa_trial_lists("" "${moved_signs}" "" "" "" "")
  _scfa_trial_answer("a name with signs that a key escapes moved")
  _scfa_trial_move(cmake/four cmake/one/walk.cmake cmake/one/walk-far.cmake)
  _scfa_trial_lists("" "${moved_neighbours}" "" "" "" "")
  _scfa_trial_answer("a pair of neighbours moved")

  _scfa_trial_git(rm -q cmake/two/cache-probe.cmake cmake/two/cache-probe.txt)
  _scfa_trial_file(cmake/six/cache-probe.cmake "function(trial_another)\n  message(STATUS \"another file\")\nendfunction()\n")
  _scfa_trial_lists("" "${moved_second}" "" "" "" "")
  _scfa_trial_answer("a pair of names with another file")
  _scfa_trial_move(cmake/six cmake/two/cache-probe.cmake cmake/two/cache-probe.txt)
  _scfa_trial_file(cmake/three/cache-probe.cmake "a third file\n")
  _scfa_trial_lists("" "${moved_second}${third}" "" "" "" "")
  _scfa_trial_answer("a third file beside a moved pair of names")
  _scfa_trial_move(cmake/six/other-probe.cmake cmake/two/cache-probe.cmake)
  _scfa_trial_move(cmake/six/other-probe.txt cmake/two/cache-probe.txt)
  _scfa_trial_file(cmake/six/cache-probe.cmake "a new file in the place of the moved one\n")
  _scfa_trial_lists("" "${moved_second}" "" "" "" "")
  _scfa_trial_answer("a new file takes the allowance of a moved name")
  _scfa_trial_move(cmake/six cmake/two/cache-probe.cmake)
  _scfa_trial_lists("" "${moved_second}" "" "" "" "")
  _scfa_trial_answer("one file of a name moved and the other stayed")
  _scfa_trial_move(cmake/six cmake/two/cache-probe.cmake cmake/two/cache-probe.txt)
  _scfa_trial_move(cmake/six/cache-probe.awk cmake/word.cmake)
  _scfa_trial_lists("" "${moved_second}" "" "" "" "")
  _scfa_trial_answer("two names became one")
endfunction()
