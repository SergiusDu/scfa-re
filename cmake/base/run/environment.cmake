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
    # Windows has variables that are set to nothing, as GitHub sets an `env:` without a value. CMake calls such a one
    # defined, and its reading a reading of nothing: https://github.com/Draiget/scfa-re/issues/1076
    cmake_diagnostic(PUSH)
    cmake_diagnostic(SET CMD_UNINITIALIZED IGNORE)
    set(value "$ENV{${name}}")
    cmake_diagnostic(POP)
  endif()
  set(${out} "${value}" PARENT_SCOPE)
endfunction()
