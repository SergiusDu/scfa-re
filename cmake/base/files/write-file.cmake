include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/641
#
# Reads files that another process may replace and starts a separate process for atomic writes.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#failing-first-loud-seen
include("${CMAKE_CURRENT_LIST_DIR}/../run/run.cmake")

function(scfa_write_file failed file text)
  scfa_ask(written WHY "whether the exact bytes were written"
    EACH_END_BECAUSE "the caller keeps the existing file if the write fails"
    COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/atomic-byte-replacement.cmake" -- "${file}" "${text}"
    WORKING_DIRECTORY "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../.." ERROR_QUIET)
  set(${failed} "${written_END}" PARENT_SCOPE)
endfunction()

# Sets <out> to the text of <file>, which another process may replace at this moment, and to "" when it cannot be read.
# Windows refuses a file that is just being replaced, and file(READ) would end this process then.
function(scfa_read_file out file)
  if(NOT CMAKE_HOST_WIN32)
    file(READ "${file}" text)
    set(${out} "${text}" PARENT_SCOPE)
    return()
  endif()
  foreach(attempt RANGE 20)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E cat "${file}"
      RESULT_VARIABLE failed OUTPUT_VARIABLE text ERROR_QUIET ENCODING UTF-8)
    if(failed EQUAL 0 AND NOT text STREQUAL "") # a file that goes away while it is read reads as empty
      string(REPLACE "\r\n" "\n" text "${text}")
      set(${out} "${text}" PARENT_SCOPE)
      return()
    endif()
  endforeach()
  set(${out} "" PARENT_SCOPE)
endfunction()
