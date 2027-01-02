include("${CMAKE_CURRENT_LIST_DIR}/../least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/641
#
# Verifies the exact bytes before replacing the file readers are using.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#failing-first-loud-seen
include("${CMAKE_CURRENT_LIST_DIR}/../marks/fault.cmake")

set(file "${CMAKE_ARGV4}")
set(text "${CMAKE_ARGV5}")
string(RANDOM LENGTH 8 random)
string(REGEX REPLACE "[^/]+$" ".\\0.${random}" made "${file}")
file(WRITE "${made}" "${text}")
string(SHA256 wanted "${text}")
file(SHA256 "${made}" have)
if(NOT have STREQUAL wanted AND CMAKE_HOST_WIN32)
  string(REPLACE "\n" "\r\n" text "${text}")
  string(SHA256 wanted "${text}")
endif()
if(NOT have STREQUAL wanted)
  file(REMOVE "${made}")
  scfa_fault(file-stays FOUND "the write did not preserve the bytes of ${file}"
    NEEDED "the complete text before replacing the existing file" NEXT "Check whether the disk is full")
endif()
file(RENAME "${made}" "${file}")
