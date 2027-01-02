include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# What a build plan names and what a build puts beside the game, and the rows that say which part a test program belongs
# to. Each test writes some kB, into its own folder.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/test.cmake")

function(scfa_register_tests_of_built_files)
  scfa_test_cmake(plan_paths LABEL Launch
    BREAKS "a build plan takes something of one computer alone, and the game differs by who built it"
    READS tests/launch/plan-paths.cmake cmake/launch/check-plan-paths.cmake cmake/base cmake/cache
    COMMAND "-DWORK=${PROJECT_BINARY_DIR}/plan-paths-test" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/plan-paths.cmake")
  scfa_test_cmake(data_folder LABEL Launch
    BREAKS "a changed, added or removed file of data/scfa does not reach the built game"
    READS tests/launch/data-folder.cmake cmake/assets/engine-data cmake/base
    COMMAND "-DBUILD=${PROJECT_BINARY_DIR}" "-DWORK=${PROJECT_BINARY_DIR}/data-folder-test"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/data-folder.cmake")
  scfa_test_cmake(parts_of_programs LABEL Launch
    BREAKS "a test program of several folders runs for the wrong part of the project, or for none"
    READS tests/launch/parts-of-programs.cmake cmake/base cmake/settings
    COMMAND -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/parts-of-programs.cmake")
  # The sanitizers of the LLVM that the build has fetched. Elsewhere the build of `scfa test memory` itself shows it.
  if(SCFA_PLATFORM_MACOS)
    scfa_test_cmake(sanitizers_start LABEL Launch
      BREAKS "a program with a sanitizer does not start on macOS, so no test there looks for wrong memory"
      READS tests/launch/sanitizers-start.cmake cmake/cache/bring-tools.cmake cmake/settings/tools.cmake
      COMMAND "-DCOMPILER=${CMAKE_C_COMPILER}" "-DSDK=${CMAKE_OSX_SYSROOT}"
        "-DWORK=${PROJECT_BINARY_DIR}/sanitizers-test" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/sanitizers-start.cmake")
  endif()
endfunction()
