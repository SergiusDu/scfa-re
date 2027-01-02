# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/988
#
# A part of tests/launch/with.cmake: a person's work in a folder that is not whole stays.
#
#   cmake -DWORK=<folder> -P tests/launch/with/ended-person.cmake
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/base/repositories.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/base/ended-in-between.cmake")
begin_part(11/alice)
# A person can work in a folder that is not whole, too.
leave_before(scfa-master)
git(_ "${TRIAL}" -c commit.gpgSign=false commit --quiet --allow-empty --message "somebody's")
scfa(clean)
there_is("a commit stays, though there is no file yet" ON "${TRIAL}/.git")
delete("${TRIAL}")
leave_half_written()
write("${TRIAL}/a" "me")
scfa(clean)
expect("a shorter file that git did not write stays" 1 "not committed")
delete("${TRIAL}")
leave_half_deleted()
write("${TRIAL}/b" "somebody's\n")
git(_ "${TRIAL}" add b)
delete("${TRIAL}/b")
scfa(clean)
expect("what a person gave to git stays" 1 "not committed")
delete("${TRIAL}")

scfa(test dev with 1)
end_at("refs/worktree/scfa-unfinished")
scfa(clean)
end_at()
expect("`clean` that cannot say what it begins" 1)
there_is("deletes nothing" ON "${TRIAL}/a")

# In an unfinished folder a person's work stays as well.
mark_unfinished()
delete("${TRIAL}/b")
write("${TRIAL}/notes" "somebody's\n")
scfa(test dev with 1)
expect("a person's file in an unfinished folder stays" 1 "notes" "git worktree remove" "!INNER")
scfa(clean)
expect("`clean` leaves it too" 1 "notes")
delete("${TRIAL}/notes")
write("${TRIAL}/a" "o")
scfa(clean)
expect("and a file that a person changed" 1 "not committed")
delete("${TRIAL}/a")
scfa(clean)
expect("without them the folder goes" 0 "my [a] checkout-with")
end_part()
