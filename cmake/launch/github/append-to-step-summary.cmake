include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Puts a text behind what the page of a step on GitHub (GITHUB_STEP_SUMMARY) says already.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#record
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/write.cmake")

# Each step has a file of its own, so nobody else writes between the reading and the writing.
function(scfa_append_to_step_summary file text)
  set(before "")
  if(EXISTS "${file}")
    file(READ "${file}" before)
  endif()
  scfa_write("${file}" CONTENT "${before}${text}" WHY "whoever looks at the job on GitHub sees it on its first page")
endfunction()
