include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# A test run on the build host. It names what the script reads and which programs it needs from this build.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests

function(scfa_test_script name)
  cmake_parse_arguments(PARSE_ARGV 1 it "" "PYTHON;BREAKS;LABEL" "CMAKE;ENVIRONMENT;READS;NEEDS")
  scfa_look_at_marks(scfa_test_script "${name}" it)
  if(DEFINED it_CMAKE)
    list(GET it_CMAKE -1 file)
    if(NOT file MATCHES "[.]cmake$" OR NOT EXISTS "${file}")
      scfa_fault(test-script FOUND "${name} has no CMake script at the end of its command"
        NEEDED "a literal path to an existing CMake script" NEXT "Finish its CMAKE arguments with -P and the script path")
    endif()
    add_test(NAME ${name} COMMAND "${CMAKE_COMMAND}" ${it_CMAKE}
      BUILD_DEPENDS "${file}" ${it_NEEDS} WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    scfa_test_reads(${name} ${it_READS})
    scfa_value_of(label it_LABEL)
    scfa_value_of(environment it_ENVIRONMENT)
    _scfa_mark_test(${name} "${it_BREAKS}" "${label}" "${environment}")
    return()
  endif()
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

function(scfa_test_cmake name)
  cmake_parse_arguments(PARSE_ARGV 1 it "" "BREAKS;LABEL" "COMMAND;READS;NEEDS")
  scfa_look_at_marks(scfa_test_cmake "${name}" it)
  list(GET it_COMMAND -1 file)
  set(depends "${file}" ${it_NEEDS})
  list(REMOVE_DUPLICATES depends)
  add_test(NAME ${name} COMMAND "${CMAKE_COMMAND}" ${it_COMMAND}
    BUILD_DEPENDS ${depends} WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
  scfa_test_reads(${name} ${it_READS})
  scfa_value_of(label it_LABEL)
  _scfa_mark_test(${name} "${it_BREAKS}" "${label}" "")
endfunction()

function(scfa_test_binary name)
  cmake_parse_arguments(PARSE_ARGV 1 it "" "PROGRAM;BREAKS;LABEL" "")
  scfa_look_at_marks(scfa_test_binary "${name}" it)
  add_test(NAME "${name}" COMMAND "${it_PROGRAM}")
  scfa_test_starts("${name}" "${it_PROGRAM}")
  _scfa_mark_test("${name}" "${it_BREAKS}" "${it_LABEL}" "")
endfunction()
