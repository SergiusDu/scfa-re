include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# A test that is a script of Python and no program of this build: test.cmake says its words.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests

function(scfa_test_script name)
  cmake_parse_arguments(PARSE_ARGV 1 it "" "PYTHON;BREAKS;LABEL" "READS")
  scfa_look_at_marks(scfa_test_script "${name}" it)
  find_program(SCFA_PYTHON3 NAMES python3 python OPTIONAL)
  if(NOT SCFA_PYTHON3)
    return() # the workflows have one
  endif()
  _scfa_in_checkout(file "${it_PYTHON}")
  add_test(NAME ${name} COMMAND "${SCFA_PYTHON3}" "${file}" BUILD_DEPENDS "${file}")
  cmake_path(GET it_PYTHON PARENT_PATH folder) # what it reads and imports lies beside it
  scfa_value_of(reads it_READS)
  scfa_test_reads(${name} "${folder}" ${reads})
  set_tests_properties(${name} PROPERTIES SCFA_EACH_RUN "no row can name the parts of Python that a script brings in")
  scfa_value_of(label it_LABEL)
  _scfa_mark_test(${name} "${it_BREAKS}" "${label}" "")
endfunction()
