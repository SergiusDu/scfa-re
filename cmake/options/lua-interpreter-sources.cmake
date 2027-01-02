include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Which files hold the instructions of the Lua interpreter: the rows FOR interpreter are for them.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#how-it-works

# Sets <out> to their paths below src.
function(scfa_lua_interpreter_sources out)
  set(${out} lua/LuaObject.cpp PARENT_SCOPE)
endfunction()
