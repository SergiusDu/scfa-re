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
file(GLOB parts "${CMAKE_CURRENT_LIST_DIR}/with/*.cmake")
set(commands "")
foreach(part IN LISTS parts)
  if(commands)
    list(APPEND commands COMMAND)
  endif()
  list(APPEND commands "${CMAKE_COMMAND}" "-DWORK=${WORK}" -P "${part}")
endforeach()
scfa_run(WHY "each part of tests/launch/with/ holds, see the lines with WRONG" COMMAND ${commands})
