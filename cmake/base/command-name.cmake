# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# The name of the command, and what recognizes the names that it had, for what an earlier one of these commands made.
#
# Scripts of the shell and of cmd cannot read this file, so they and the guides write the name out.
# tests/launch/EntryRules.cpp finds each that writes another one.
#
# Engine addition: https://github.com/Draiget/scfa-re/issues/610
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

include_guard(GLOBAL)

# Sets <out> to today's name.
function(scfa_command_name out)
  set(${out} scfa PARENT_SCOPE)
endfunction()

# Sets <out> to a regular expression: launch/scfa-re, scfa-re and today's.
function(scfa_command_names out)
  set(${out} "(launch[/\\])?scfa(-re)?" PARENT_SCOPE)
endfunction()

# Sets <out> to the names of the programs that `path` made once, in the same folder.
function(scfa_command_old_programs out)
  set(${out} scfa-re PARENT_SCOPE)
endfunction()
