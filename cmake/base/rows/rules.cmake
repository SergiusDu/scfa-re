include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Reads the rows of cmake/settings/rules.cmake: what a fault says of its rule.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#one-source

# One row, kept for scfa_rule_of.
function(scfa_rule name)
  cmake_parse_arguments(PARSE_ARGV 1 row "" "BORDER;HOME;PAGE;REASON" "")
  set_property(GLOBAL APPEND PROPERTY SCFA_RULES "${name}")
  foreach(key IN ITEMS BORDER HOME PAGE REASON)
    set_property(GLOBAL PROPERTY "SCFA_RULE_${name}_${key}" "${row_${key}}")
  endforeach()
endfunction()

# The coverage check reads these rows from cmake/settings/rules.cmake.
function(scfa_rule_change name)
  return()
endfunction()

# Sets <out> to what stands behind <key> in the row of the rule <name>, "" for a name without a row.
function(scfa_rule_of out name key)
  get_property(read GLOBAL PROPERTY SCFA_RULES SET)
  if(NOT read)
    include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../settings/rules.cmake")
  endif()
  get_property(value GLOBAL PROPERTY "SCFA_RULE_${name}_${key}")
  set(${out} "${value}" PARENT_SCOPE)
endfunction()
