# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/988
#
# A part of tests/launch/with.cmake: a line is ended while git notes what it makes or has deleted.
#
#   cmake -DWORK=<folder> -P tests/launch/with/ended-notes.cmake
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/base/repositories.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/base/ended-in-between.cmake")
begin_part(11/alice)
goes_on("leave_before scfa-master" "leave_before scfa-made" leave_empty leave_without_link)

leave_only_the_note()
scfa(clean)
git(noted "${CHECKOUT}" worktree list)
git(mark "${CHECKOUT}" for-each-ref refs/worktree)
string(REGEX REPLACE "[^\n]" "" lines "${noted}")
same("`clean` ends what the last one had begun" "${lines}${mark}" "")

# git was ended while it made the folder and holds it locked, and then a person deleted the folder.
leave_empty()
delete("${TRIAL}")
scfa(test dev with 1)
expect("`with` makes the folder again that git holds locked" 0 "INNER" "a=of 1 with=1")
end_part()
