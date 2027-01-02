include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Links the program that plays recorded games (tools/replays) into the launch tests, with a stand-in for headless.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/target.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../tools/replays/replays-program.cmake")

# <stand_in> is what both test files start in place of headless.
function(scfa_add_replay_player_to_launch_tests stand_in)
  scfa_sources_of_replays_program(player)
  target_sources(scfa_launch_tests PRIVATE ${player})
  scfa_target(scfa_test_headless KIND EXECUTABLE FOR "stands for headless in the tests of the program that plays recorded games"
    SOURCES "${stand_in}" EXCLUDE_FROM_ALL)
  target_include_directories(scfa_test_headless PRIVATE "${PROJECT_SOURCE_DIR}/src")
  target_link_libraries(scfa_test_headless PRIVATE scfa_codegen # the settings of every program in src and tools
    $<$<PLATFORM_ID:Windows>:shell32>)
  set_target_properties(scfa_test_headless PROPERTIES FOLDER "Tests/Toolchain")
  add_dependencies(scfa_launch_tests scfa_test_headless)
  scfa_path_for_tests(stand-in-headless "$<TARGET_FILE:scfa_test_headless>")
endfunction()
