# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/940
#
# scfa_frames (Main.cpp): a project of its own, so that it is built without the game.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION}) # CMake looks for this very command
project(ScfaFrames LANGUAGES CXX)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/tools/program.cmake")
scfa_tool_program(scfa_frames FOR "compares the pictures of a scripted scene" SOURCES Main.cpp Frames.cpp)
