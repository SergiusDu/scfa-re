include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1090
#
# How each tool's archive becomes its folder in the cache. What decides the content of such a folder stands in this file, in
# <name>-steps.cmake beside it and, where a row has several archives, in further-archives.cmake, and nowhere else: their code is
# in the folder's name (_scfa_tool_place in cmake/cache/bring-tools.cmake), so another step gives another folder, and a step
# of one tool leaves those of the others.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#states
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/glob.cmake")

# Unpacks <archive> into <folder>, of it only what fits the patterns behind them. The files get the time of now, by a call
# of its own: the word TOUCH of ARCHIVE_EXTRACT is newer than the oldest CMake that runs this.
function(_scfa_unpack_tool archive folder)
  set(only "")
  if(ARGN)
    set(only PATTERNS ${ARGN})
  endif()
  file(ARCHIVE_EXTRACT INPUT "${archive}" DESTINATION "${folder}" ${only})
  scfa_glob_pattern(pattern "${folder}")
  file(GLOB_RECURSE files LIST_DIRECTORIES OFF "${pattern}/*")
  if(files)
    file(TOUCH_NOCREATE ${files})
  endif()
endfunction()
