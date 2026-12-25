# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# A variable that nobody has set stops the configure. CMake alone takes it for an empty text without a word, so a
# misspelt name was found only by what went wrong behind it. A CMake before 4.4 cannot look for them; the workflows and
# `scfa` have a newer one (cmake/settings/tools.cmake, ALL cmake).
# https://cmake.org/cmake/help/v4.5/command/cmake_diagnostic.html
include_guard(GLOBAL)

# For the folder that calls it and those below. Every such variable is told, then nothing is generated.
macro(scfa_strict)
  if(COMMAND cmake_diagnostic)
    cmake_diagnostic(SET CMD_UNINITIALIZED SEND_ERROR)
  endif()
endmacro()

# add_subdirectory for the files of a library, which are not ours to change.
macro(scfa_add_library_folder)
  if(COMMAND cmake_diagnostic)
    cmake_diagnostic(PUSH)
    cmake_diagnostic(SET CMD_UNINITIALIZED IGNORE)
  endif()
  add_subdirectory(${ARGV})
  if(COMMAND cmake_diagnostic)
    cmake_diagnostic(POP)
  endif()
endmacro()
