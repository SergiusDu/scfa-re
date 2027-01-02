include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Writes what the configure did into CMake's own log of it, so that it can be read afterwards.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#record

# Sets <out> to the file that called, as a path from the root of the checkout, and never a place on somebody's computer.
function(scfa_who out)
  cmake_path(SET root NORMALIZE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../..")
  set(who "${CMAKE_CURRENT_LIST_FILE}")
  cmake_path(IS_PREFIX root "${who}" ours)
  if(ours)
    cmake_path(RELATIVE_PATH who BASE_DIRECTORY "${root}")
  else()
    cmake_path(GET who FILENAME who)
  endif()
  set(${out} "${who}" PARENT_SCOPE)
endfunction()

# One thing that was done: its <kind>, as program or file, its <name> and the <text> for people. A script has no such log.
function(scfa_keep_note kind name text)
  if(NOT CMAKE_SCRIPT_MODE_FILE)
    scfa_who(who)
    message(CONFIGURE_LOG "scfa ${kind}: ${name}\nby: ${who}\n${text}")
  endif()
endfunction()
