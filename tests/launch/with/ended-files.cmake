# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/988
#
# A part of tests/launch/with.cmake: a line is ended while git writes or deletes the files.
#
#   cmake -DWORK=<folder> -P tests/launch/with/ended-files.cmake
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/base/repositories.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/base/ended-in-between.cmake")
begin_part(11/alice)
goes_on(leave_half_written leave_half_written_on_windows leave_half_deleted)
end_part()
