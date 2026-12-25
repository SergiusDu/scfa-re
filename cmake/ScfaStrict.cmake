# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# A variable that nobody has set stops the configure. CMake alone takes it for an empty text without a word, so a
# misspelt name was found only by what went wrong behind it.
# https://cmake.org/cmake/help/v4.5/command/cmake_diagnostic.html
include_guard(GLOBAL)

# For the folder that calls it and those below. Every such variable is told, then nothing is generated.
function(scfa_strict)
  cmake_diagnostic(SET CMD_UNINITIALIZED SEND_ERROR) # goes on to the caller
endfunction()

# add_subdirectory for the files of a library, which are not ours to change. A macro, as a library hands variables to the
# folder that adds it, and a function would keep them.
macro(scfa_add_library_folder)
  cmake_diagnostic(PUSH)
  cmake_diagnostic(SET CMD_UNINITIALIZED IGNORE)
  add_subdirectory(${ARGV})
  cmake_diagnostic(POP)
endmacro()
