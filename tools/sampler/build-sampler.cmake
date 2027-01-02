# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Builds scfa_sampler (Main.cpp), which shows where the time of a program goes, from any folder. It is for 64-bit Windows.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
#
#   cmake -P tools/sampler/build-sampler.cmake
#   build/sampler-tool/scfa_sampler --help
#
# It needs CMake, Ninja and a C++ compiler, and does nothing when no source of the program changed.

# Engine addition: https://github.com/Draiget/scfa-re/issues/940
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/deps/host-check-program.cmake")

cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH ROOT)
cmake_path(GET ROOT PARENT_PATH ROOT)
scfa_small_tool(program scfa_sampler tools/sampler "${ROOT}/build/sampler-tool")
message(STATUS "${program}")
