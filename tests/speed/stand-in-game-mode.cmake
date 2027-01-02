include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# A library that answers as GameMode's, for the test speed: the client asks GameMode for the processors on Linux.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/test.cmake")

function(scfa_add_stand_in_game_mode)
  if(NOT SCFA_PLATFORM_LINUX OR SCFA_PLATFORM_ANDROID)
    return() # GameMode is a service of Linux
  endif()
  scfa_test_module(scfa_stand_in_game_mode FOR "answers as the library of GameMode, for the test speed"
    SOURCES tests/speed/StandInGameMode.cpp)
  target_link_libraries(scfa_stand_in_game_mode PRIVATE scfa_codegen) # the settings of every program in src and tools
  # The client opens it by the name of the real one.
  set_target_properties(scfa_stand_in_game_mode PROPERTIES PREFIX lib OUTPUT_NAME gamemode SUFFIX ".so.0"
    LIBRARY_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/tests/stand-in-game-mode")
endfunction()
