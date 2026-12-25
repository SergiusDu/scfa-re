# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Adds the folder of a library. cmake/base/least.cmake lets a variable that nobody has set stop the configure, and the
# files of a library are not ours to change.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#old-ways
include_guard(GLOBAL)

# As add_subdirectory. A macro, as a library hands variables to the folder that adds it, and a
# function would keep them.
macro(scfa_add_library_folder)
  cmake_diagnostic(PUSH)
  cmake_diagnostic(SET CMD_UNINITIALIZED IGNORE)
  cmake_diagnostic(SET CMD_NON_TARGET_DIRECTIVE IGNORE)
  add_subdirectory(${ARGV})
  cmake_diagnostic(POP)
endmacro()
