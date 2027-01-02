# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# One of several programs that read the files in LIST at once: each OF-th line from line PART on. Writes "<digest> <file>" for
# each into LIST.PART, "none <file>" when it is not there, "folder <file>" for a folder.
# For read-by-tests.cmake.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#only-what-changed
#
#   cmake -DLIST=<file> -DPART=<number> -DOF=<how many> -P cmake/launch/contents.cmake
include("${CMAKE_CURRENT_LIST_DIR}/../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/write.cmake")
file(STRINGS "${LIST}" files)
set(text "")
set(at 0)
foreach(file IN LISTS files)
  math(EXPR mine "${at} % ${OF}")
  math(EXPR at "${at} + 1")
  if(mine EQUAL PART)
    set(digest none)
    if(IS_DIRECTORY "${file}")
      set(digest folder)
    elseif(EXISTS "${file}")
      file(SHA256 "${file}" digest)
    endif()
    string(APPEND text "${digest} ${file}\n")
  endif()
endforeach()
scfa_write("${LIST}.${PART}" CONTENT "${text}" WHY "the program that started this one reads it")
