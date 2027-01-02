include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# The commands of `scfa`, the tools that it fetches and the files that a build keeps, each on a small project of its own
# with the real programs. Each test writes some kB, engine_archive less than 1 MB, into its own folder.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/test.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/test-script.cmake")

# What `scfa` keeps, leaves out and tells.
function(scfa_register_tests_of_commands)
  _scfa_launch_script(configured "`scfa` leaves CMake out though a file that it reads has changed"
    NEEDS "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/repository-of-configured-commands.cmake"
    ARGUMENTS "-DWORK=${PROJECT_BINARY_DIR}/configured-test" "-DNINJA=${CMAKE_MAKE_PROGRAM}"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/configured.cmake")
  _scfa_launch_script(record "the record of a test run has tests of another run, or lacks some of its own"
    ARGUMENTS "-DWORK=${PROJECT_BINARY_DIR}/record-test" "-DNINJA=${CMAKE_MAKE_PROGRAM}"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/record.cmake")
  _scfa_launch_script(passed_tests "a test is left out though something that it reads has changed"
    ARGUMENTS "-DWORK=${PROJECT_BINARY_DIR}/passed-tests-test" "-DNINJA=${CMAKE_MAKE_PROGRAM}"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/passed-tests.cmake")
  _scfa_launch_script(profile "`scfa profile` keeps a profile whose games counted two states of the code"
    ARGUMENTS "-DWORK=${PROJECT_BINARY_DIR}/profile-test" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/profile-of-one-state.cmake")
endfunction()

# Which tools a build gets, and what the job of each night makes of the answers of servers.
function(scfa_register_tests_of_tools)
  _scfa_launch_script(tool_updates "the job of each night misses a known vulnerability or raises a wrong row"
    NEEDS "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/tool-answers.cmake"
    ARGUMENTS -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/tool-updates.cmake")
  _scfa_launch_script(tool_report "a server that is silent for one night makes the job forget what it has reported"
    NEEDS "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/tool-answers.cmake"
    ARGUMENTS "-DWORK=${PROJECT_BINARY_DIR}/tool-report-test" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/tool-report.cmake")
  _scfa_launch_script(bring_tools "a build tool that is missing or too old is not fetched, and the build stops"
    ARGUMENTS "-DWORK=${PROJECT_BINARY_DIR}/bring-tools-test" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/bring-tools.cmake")
endfunction()

# What a build makes once, links its tests from and reports of itself.
function(scfa_register_tests_of_kept_files)
  _scfa_launch_script(lost_files "a library that the build makes once does not come again when one of its headers is gone"
    NEEDS "${PROJECT_BINARY_DIR}/CMakeCache.txt"
    ARGUMENTS "-DBUILD=${PROJECT_BINARY_DIR}" "-DWORK=${PROJECT_BINARY_DIR}/lost-files-test"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/lost-files.cmake")
  _scfa_launch_script(engine_archive "a test links a part of the engine only, or an engine from before a change"
    NEEDS "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/parent-build-tools.cmake" "${PROJECT_BINARY_DIR}/CMakeCache.txt"
    ARGUMENTS "-DBUILD=${PROJECT_BINARY_DIR}" "-DWORK=${PROJECT_BINARY_DIR}/engine-archive-test"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/engine-archive.cmake")
  _scfa_launch_script(build_info "a build reports another commit or version than the one that it was made from"
    NEEDS "${PROJECT_SOURCE_DIR}/cmake/engine/build-info.cmake"
    ARGUMENTS "-DSCFA_ROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${PROJECT_BINARY_DIR}/build-info-test"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../release/BuildInfoTests.cmake")
endfunction()

# A script starts the commands, which read all but the sources of the game.
function(_scfa_launch_script name breaks)
  cmake_parse_arguments(PARSE_ARGV 2 it "" "" "NEEDS;ARGUMENTS")
  scfa_test_script(${name} LABEL Launch BREAKS "${breaks}" READS . !src !data !tests tests/launch tests/release
    NEEDS ${it_NEEDS} CMAKE ${it_ARGUMENTS})
endfunction()
