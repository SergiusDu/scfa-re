include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What the environment of this run says. "$ENV{NAME}" stops a configure when nobody has set NAME, also behind a DEFINED in
# the same `if`, as CMake puts the values in before it looks at the first word.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#old-ways

# Sets <out> to the variable <name> of the environment, or to "" when nobody has set it.
function(scfa_environment out name)
  set(value "")
  if(DEFINED ENV{${name}})
    set(value "$ENV{${name}}")
  endif()
  set(${out} "${value}" PARENT_SCOPE)
endfunction()
