include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Builds the test that checks the x87 reference workflow and records its configure inputs.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
function(scfa_add_x87_workflow_tests)
  # tests/x87_soft/X87WorkflowTests.cpp holds the workflow's path filter equal to these files, what they include and the
  # toolchain files of its builds, and its jobs to every part of every set.
  scfa_target(scfa_x87_workflow_tests KIND EXECUTABLE FOR "checks the x87 reference workflow"
    SOURCES "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/X87WorkflowTests.cpp" EXCLUDE_FROM_ALL)
  target_link_libraries(scfa_x87_workflow_tests PRIVATE scfa_x87_cases scfa_checkout_for_tests gtest_main)
  # The three programs the workflow runs, and their libraries. Not scfa_x87_oracle and scfa_x87_hard_cases: what they make
  # is stored in tests/x87_reference, and only a change there changes a check.
  set(_scfa_x87_inputs "")
  foreach(_target scfa_x87_soft scfa_x87_cases scfa_x87_soft_tests scfa_x87_soft_digest scfa_x87_workflow_tests)
    get_target_property(_sources ${_target} SOURCES)
    list(APPEND _scfa_x87_inputs ${_sources})
  endforeach()
  scfa_glob_pattern(_scfa_x87_root "${PROJECT_SOURCE_DIR}")
  include("${PROJECT_SOURCE_DIR}/cmake/base/rows/settings.cmake")
  scfa_command_settings(_scfa_x87_settings "${PROJECT_SOURCE_DIR}")
  # The profile that the ARM64 build of the workflow takes, the names it is found by, and what makes both ready: another
  # recording gives the routines another machine code.
  scfa_processors(_scfa_x87_rows ANDROID ARM64)
  list(GET _scfa_x87_rows 0 _scfa_x87_row)
  scfa_processor_profile(_scfa_x87_profile "${_scfa_x87_row}" ANDROID)
  # One for a single compiler goes before it, so each of them counts from the day it is stored.
  cmake_path(GET _scfa_x87_profile FILENAME _scfa_x87_name)
  string(REGEX REPLACE "(-[a-z]+-[0-9]+)?[.]profdata$" "" _scfa_x87_name "${_scfa_x87_name}")
  file(GLOB _scfa_x87_profiles CONFIGURE_DEPENDS "${_scfa_x87_root}/cmake/options/pgo/${_scfa_x87_name}*.profdata")
  list(APPEND _scfa_x87_inputs
    ${_scfa_x87_profiles}
    "${PROJECT_SOURCE_DIR}/tests/checkout/Checkout.cpp"
    "${PROJECT_SOURCE_DIR}/tests/checkout/target.cmake"
    "${PROJECT_SOURCE_DIR}/cmake/options/pgo/apple-to-ndk.txt"
    "${PROJECT_SOURCE_DIR}/cmake/options/pgo-names.cmake"
    # Intel's results: the program holds the hard cases, scfa_x87_soft_digest reads the digests.
    "${_scfa_x87_hard_cases}"
    "${PROJECT_SOURCE_DIR}/tests/x87_reference/digests.txt"
    # The compiler settings; the tests read the toolchain files from the two builds the workflow makes.
    "${CMAKE_CURRENT_FUNCTION_LIST_FILE}"
    "${PROJECT_SOURCE_DIR}/cmake/engine/x87.cmake"
    "${PROJECT_SOURCE_DIR}/cmake/engine/x87-codegen.cmake"
    "${PROJECT_SOURCE_DIR}/cmake/engine/gates/check-x87-commands.cmake"
    "${PROJECT_SOURCE_DIR}/cmake/options/codegen.cmake"
    "${PROJECT_SOURCE_DIR}/cmake/options/compile/compiler-cache.cmake"
    ${_scfa_x87_settings}
    "${PROJECT_SOURCE_DIR}/.github/workflows/x87-reference.yml"
    # What the workflow builds, and with which NDK, and which row of cmake/settings a build gets. The rest of the command
    # (cmake/launch) can stop the workflow and not change its programs.
    "${PROJECT_SOURCE_DIR}/cmake/launch/checks/x87-reference.cmake"
    "${PROJECT_SOURCE_DIR}/cmake/launch/check-part.cmake"
    "${PROJECT_SOURCE_DIR}/cmake/launch/workflows.cmake"
    "${PROJECT_SOURCE_DIR}/cmake/launch/commands/check.cmake"
    "${PROJECT_SOURCE_DIR}/tests/x87_soft/workflow.cmake"
    "${PROJECT_SOURCE_DIR}/.github/actions/**"
    "${PROJECT_SOURCE_DIR}/cmake/options/settings.cmake"
    "${PROJECT_SOURCE_DIR}/cmake/options/row-fields.cmake"
    "${PROJECT_SOURCE_DIR}/cmake/options/expression-rows.cmake"
    "${PROJECT_SOURCE_DIR}/cmake/options/named-options.cmake"
    "${PROJECT_SOURCE_DIR}/cmake/options/apply-settings.cmake"
    "${PROJECT_SOURCE_DIR}/cmake/options/choices-of-this-build.cmake"
    "${PROJECT_SOURCE_DIR}/cmake/options/switches-that-fit.cmake"
    "${PROJECT_SOURCE_DIR}/cmake/base/least.cmake"
    "${PROJECT_SOURCE_DIR}/cmake/base/rows/settings.cmake"
    # What every configured build reads (workflow-build-filter in tools/project-rules/families/workflows). After such a
    # change the comparison with the base's program says whether the sets run.
    "${PROJECT_SOURCE_DIR}/.gitmodules"
    "${PROJECT_SOURCE_DIR}/CMakeLists.txt"
    "${PROJECT_SOURCE_DIR}/CMakePresets.json"
    "${PROJECT_SOURCE_DIR}/dependencies/patches/**"
    "${PROJECT_SOURCE_DIR}/dependencies/zlib"
    "${PROJECT_SOURCE_DIR}/docs/reference/SWITCHES.md")
  list(JOIN _scfa_x87_inputs "\n" _scfa_x87_inputs)
  scfa_write("${PROJECT_BINARY_DIR}/x87-inputs.txt" CONTENT "${_scfa_x87_inputs}\n"
    WHY "the test compares these build inputs with the workflow's path filter")
  # It counts the commands of each file, and a multi-configuration generator writes one for each configuration.
  get_property(_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
  if(NOT _multi_config)
    scfa_test_binary(x87_workflow PROGRAM scfa_x87_workflow_tests LABEL Sim
      BREAKS "a workflow leaves out the x87 tests after a change of what they hang on")
    set_tests_properties(x87_workflow PROPERTIES SCFA_EACH_RUN
      "it compares the commands of this build with workflows and digests")
  endif()
  set_target_properties(scfa_x87_workflow_tests PROPERTIES FOLDER "Tests/Sim")
endfunction()
