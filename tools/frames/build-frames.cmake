# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Builds scfa_frames (Main.cpp), which compares the pictures of a scripted scene, from any folder.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
#
#   cmake -P tools/frames/build-frames.cmake
#   build/frames-tool/scfa_frames --help
#
# It needs CMake, Ninja and a C++ compiler, and does nothing when no source of the program changed.

# Engine addition: https://github.com/Draiget/scfa-re/issues/940
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/deps/host-check-program.cmake")

cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH ROOT)
cmake_path(GET ROOT PARENT_PATH ROOT)
scfa_small_tool(program scfa_frames tools/frames "${ROOT}/build/frames-tool")
message(STATUS "${program}")
