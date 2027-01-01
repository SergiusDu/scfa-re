include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Shows what CMake has recorded of the last build or test run, when a command of `scfa` has --times.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#record

# For --times: this command builds or tests in <folder>, whole path. What stands there already is of an earlier one.
function(scfa_times_in folder)
  set(before "")
  if(EXISTS "${folder}/record/last.md")
    file(SHA256 "${folder}/record/last.md" before)
  endif()
  set_property(GLOBAL PROPERTY SCFA_TIMES_FOLDER "${folder}")
  set_property(GLOBAL PROPERTY SCFA_TIMES_BEFORE "${before}")
endfunction()

# With --times: what took how long in this command, and what the caches gave. Called where a command ends, also a failed one.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#record
function(scfa_show_times)
  get_property(folder GLOBAL PROPERTY SCFA_TIMES_FOLDER)
  if(NOT SCFA_SHOW_TIMES OR SCFA_DRY_RUN OR "${folder}" STREQUAL "")
    return()
  endif()
  get_property(before GLOBAL PROPERTY SCFA_TIMES_BEFORE)
  set(now "")
  if(EXISTS "${folder}/record/last.md")
    file(SHA256 "${folder}/record/last.md" now)
  endif()
  if(now STREQUAL "${before}")
    message("No times: nothing was built or tested.")
    return()
  endif()
  file(READ "${folder}/record/last.md" page)
  string(REGEX REPLACE "</?(details|summary)>" "" page "${page}")
  message("${page}")
endfunction()

# Ends the script with <status>, or with 1 when CMake cannot choose the status or <status> is no number, but the name
# of the signal that ended a program.
