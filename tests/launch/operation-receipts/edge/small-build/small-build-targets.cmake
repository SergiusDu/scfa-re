include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The targets of the small build.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/receipt-of-each-operation.md

include("${SCFA_ROOT}/cmake/base/marks/target.cmake")
include("${SCFA_ROOT}/cmake/base/marks/test.cmake")

function(scfa_add_trial_instrumentation)
  if(INSTRUMENT)
    cmake_instrumentation(API_VERSION 1 DATA_VERSION 1.2 HOOKS postCMakeBuild
      CALLBACK "${CMAKE_COMMAND}" -E chdir "${SCFA_ROOT}" "${CMAKE_COMMAND}" "-DSCFA_ROOT=${SCFA_ROOT}" "-DWORK=${PROJECT_BINARY_DIR}"
        -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/instrumentation-callback.cmake")
  endif()
endfunction()

function(scfa_add_trial_program)
  scfa_target(receipt-program KIND EXECUTABLE FOR "shows whether a link starts after a compile that made no object"
    SOURCES receipt-program.c answer.c)
  set_target_properties(receipt-program PROPERTIES
    C_COMPILER_LAUNCHER "${EDGE_COMMAND};compile;${OBJECT_CASE}" C_LINKER_LAUNCHER "${EDGE_COMMAND};link")
  scfa_test_cmake(receipt-program BREAKS "a program with a wrong object passes for a right one" LABEL trial
    COMMAND "-DSCFA_ROOT=${SCFA_ROOT}" "-DPROGRAM=$<TARGET_FILE:receipt-program>" "-DWORK=${PROJECT_BINARY_DIR}"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/run-receipt-program.cmake"
    READS answer.c receipt-program.c)
  set_tests_properties(receipt-program PROPERTIES WORKING_DIRECTORY "${SCFA_ROOT}") # a script starts in the checkout
  scfa_step(run-receipt-test DOES "Runs the test of the small program"
    BECAUSE "a test may start only when its program was made" IN receipt-program OUT "${PROJECT_BINARY_DIR}/test.log"
    COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${PROJECT_BINARY_DIR}" --output-on-failure
      --output-log "${PROJECT_BINARY_DIR}/test.log")
endfunction()

function(scfa_add_trial_file)
  scfa_step(make-generated DOES "Makes a file, an empty or wrong one, or none" BECAUSE "the reader needs the file"
    IN answer.c OUT "${PROJECT_BINARY_DIR}/generated.txt"
    COMMAND "${EDGE_COMMAND}" produce "${GENERATED_CASE}" "${PROJECT_BINARY_DIR}/generated.txt")
  scfa_step(read-generated DOES "Reads the generated file" BECAUSE "its start shows that the file was let through"
    IN "${PROJECT_BINARY_DIR}/generated.txt" OUT "${PROJECT_BINARY_DIR}/reader.start"
    COMMAND "${EDGE_COMMAND}" consume "${PROJECT_BINARY_DIR}/reader.start")
endfunction()
