# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/940
#
# scfa_code_compare (Main.cpp): a project of its own, so that it is built without the game.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION}) # CMake looks for this very command
project(ScfaCodeCompare LANGUAGES CXX)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/platform.cmake")
scfa_platform()
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/tools/program.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/options/named-options.cmake")
function(scfa_add_code_compare)
  set(process ../../src/platform/posix/ProcessPosix.cpp)
  if(SCFA_PLATFORM_WINDOWS)
    set(process ../../src/platform/windows/ProcessWindows.cpp)
  endif()
  scfa_tool_program(scfa_code_compare FOR "compares the machine code of two builds"
    INCLUDES ../../src SOURCES Main.cpp Compare.cpp "${process}")
  scfa_named_options(options compile warnings no-min-max-macros)
  target_compile_options(scfa_code_compare PRIVATE ${options})
  if(SCFA_PLATFORM_WINDOWS)
    target_link_libraries(scfa_code_compare PRIVATE ole32 shell32)
  endif()
endfunction()
scfa_add_code_compare()
