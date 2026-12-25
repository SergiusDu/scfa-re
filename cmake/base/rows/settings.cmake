include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Which tables of cmake/settings decide a command of the compiler or linker. A step that hangs on them runs again when one
# changes; the tables for the rules of the text and of the jobs decide none, and change more often than all others.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#one-source
include("${CMAKE_CURRENT_LIST_DIR}/../files/glob.cmake")

# Sets <out> to the files of those tables in the checkout <root>. A new table counts, unless it is named here.
function(scfa_command_settings out root)
  scfa_glob_pattern(pattern "${root}")
  file(GLOB files CONFIGURE_DEPENDS "${pattern}/cmake/settings/*.cmake")
  list(FILTER files EXCLUDE REGEX "/(rules|owners|marks|exceptions|uncached)\\.cmake$")
  set(${out} "${files}" PARENT_SCOPE)
endfunction()
