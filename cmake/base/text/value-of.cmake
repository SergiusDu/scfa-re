include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# A variable whose name is put together, or which a caller may leave out: a variable that nobody has set stops a script.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#old-ways

# Sets <out> to the text of <variable>, or to "" when nobody has set it.
function(scfa_value_of out variable)
  set(text "")
  if(DEFINED ${variable})
    set(text "${${variable}}")
  endif()
  set(${out} "${text}" PARENT_SCOPE)
endfunction()
