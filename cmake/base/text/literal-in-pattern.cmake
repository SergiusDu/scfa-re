include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Writes a text so that a pattern takes each of its characters for itself.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

# Sets <out> to <text> for use in a pattern.
function(scfa_literal out text)
  string(REGEX REPLACE "([][+.*?()^$|\\\\])" "\\\\\\1" text "${text}")
  set(${out} "${text}" PARENT_SCOPE)
endfunction()
