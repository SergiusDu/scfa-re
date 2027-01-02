include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What a group of the last regular expression matched. CMake sets no CMAKE_MATCH_<n> for a group that is empty, and a
# variable that nobody has set stops a script.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#old-ways

# Sets each <out> to the group whose number stands behind it, or to "": scfa_matched(name 1 value 3).
function(scfa_matched)
  math(EXPR last "${ARGC} - 1")
  foreach(at RANGE 0 ${last} 2)
    math(EXPR behind "${at} + 1")
    set(out "${ARGV${at}}")
    set(group "${ARGV${behind}}")
    set(value "")
    if(DEFINED CMAKE_MATCH_${group})
      set(value "${CMAKE_MATCH_${group}}")
    endif()
    set(${out} "${value}" PARENT_SCOPE)
  endforeach()
endfunction()
