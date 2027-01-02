# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/988
#
# `scfa <command> with <pull requests>` on small repositories, without a network: all parts of it side by side.
#
#   cmake -DWORK=<a folder that is not there yet, or one of an earlier run> -P tests/launch/with.cmake
#
# Each script in tests/launch/with/ is a part: it asks about one thing, hangs on no other and starts the same way. So
# ctest has a test for each, with_pull_requests_<part>.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/with/base/pull-request-parts.cmake")

scfa_expect_pull_request_parts(tests/launch/with.cmake delete-a-trial-folder ended-files ended-notes ended-person folder guide lines refused)
set(part "${CMAKE_COMMAND}" "-DWORK=${WORK}")
scfa_run(WHY "each part of tests/launch/with/ holds, see the lines with WRONG"
  COMMAND ${part} -P "${CMAKE_CURRENT_LIST_DIR}/with/delete-a-trial-folder.cmake"
  COMMAND ${part} -P "${CMAKE_CURRENT_LIST_DIR}/with/ended-files.cmake"
  COMMAND ${part} -P "${CMAKE_CURRENT_LIST_DIR}/with/ended-notes.cmake"
  COMMAND ${part} -P "${CMAKE_CURRENT_LIST_DIR}/with/ended-person.cmake"
  COMMAND ${part} -P "${CMAKE_CURRENT_LIST_DIR}/with/folder.cmake"
  COMMAND ${part} -P "${CMAKE_CURRENT_LIST_DIR}/with/guide.cmake"
  COMMAND ${part} -P "${CMAKE_CURRENT_LIST_DIR}/with/lines.cmake"
  COMMAND ${part} -P "${CMAKE_CURRENT_LIST_DIR}/with/refused.cmake")
