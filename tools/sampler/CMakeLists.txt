# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/940
#
# scfa_sampler (Main.cpp): a project of its own, so that it is built without the game. It is for 64-bit Windows: the
# other systems have samplers of their own (tools/perf).
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION}) # CMake looks for this very command
project(ScfaSampler LANGUAGES CXX)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/tools/program.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/options/named-options.cmake")
function(scfa_add_sampler)
  scfa_tool_program(scfa_sampler FOR "shows where the time of a program goes"
    INCLUDES ../../src SOURCES Main.cpp Calls.cpp Watch.cpp)
  scfa_named_options(options compile warnings no-min-max-macros)
  target_compile_options(scfa_sampler PRIVATE ${options})
  target_link_libraries(scfa_sampler PRIVATE dbghelp winmm)
endfunction()
scfa_add_sampler()
