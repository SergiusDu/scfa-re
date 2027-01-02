include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/988
#
# Each script in tests/launch/with/ is a part of the test of `scfa ... with <pull requests>`. Two name all of them: ctest,
# with a test for each, and tests/launch/with.cmake, which starts them side by side.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
include("${CMAKE_CURRENT_LIST_DIR}/../../../../cmake/base/files/glob.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../../cmake/base/marks/fault.cmake")

# Stops when the scripts in tests/launch/with/ are others than <...>, the ones that <who> starts.
function(scfa_expect_pull_request_parts who)
  set(watched "")
  if(NOT CMAKE_SCRIPT_MODE_FILE)
    set(watched CONFIGURE_DEPENDS) # a script has no build that could watch the folder
  endif()
  scfa_glob_pattern(folder "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/..")
  file(GLOB scripts ${watched} "${folder}/*.cmake")
  set(there "")
  foreach(script IN LISTS scripts)
    cmake_path(GET script STEM part)
    list(APPEND there "${part}")
  endforeach()
  list(SORT there)
  set(started ${ARGN})
  list(SORT started)
  if(NOT there STREQUAL started)
    scfa_fault(test-part FOUND "${who} starts the parts ${started}, and tests/launch/with has ${there}"
      NEEDED "each part is started" NEXT "Start the new part there as the others, or take the one that is gone out")
  endif()
endfunction()
