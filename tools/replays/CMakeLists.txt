# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/908
#
# scfa_replays, the program that plays recorded games: a project of its own, so that it is built where the game is not,
# and again only when a source of its own changed. scfa_small_tool (cmake/deps/host-check-program.cmake) builds it.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION}) # CMake looks for this very command
project(ScfaReplays LANGUAGES C CXX)
include("${CMAKE_CURRENT_LIST_DIR}/replays-program.cmake")
scfa_platform()
scfa_prepare_replays_libraries()
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../cmake/deps/zlib" zlib)
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../cmake/deps/zstd" zstd)
scfa_add_replays_program()
