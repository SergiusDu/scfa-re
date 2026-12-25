include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Reads the rows of cmake/settings/marks.cmake: what a function has to be told.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#marks

# One row, kept for scfa_marks_of.
function(scfa_marks function)
  cmake_parse_arguments(PARSE_ARGV 1 row "" "LIES_IN" "GIVEN;ONE_OF;PLAIN;STANDS_FOR")
  set_property(GLOBAL APPEND PROPERTY SCFA_MARKED "${function}")
  foreach(key IN ITEMS GIVEN ONE_OF PLAIN)
    set_property(GLOBAL PROPERTY "SCFA_MARKS_${function}_${key}" "${row_${key}}")
  endforeach()
endfunction()

# Sets <out> to what stands behind <key> in the row of <function>.
function(scfa_marks_of out function key)
  get_property(read GLOBAL PROPERTY SCFA_MARKED SET)
  if(NOT read)
    include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../settings/marks.cmake")
  endif()
  get_property(value GLOBAL PROPERTY "SCFA_MARKS_${function}_${key}")
  set(${out} "${value}" PARENT_SCOPE)
endfunction()
