# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/940
#
# scfa_argorder_scan (ArgOrderScan.cpp): a project of its own, as only it needs the library of clang.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION}) # CMake looks for this very command
project(ScfaArgOrder LANGUAGES CXX)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/tools/program.cmake")
function(scfa_add_argorder_scan)
  set(SCFA_LLVM_ROOT "" CACHE PATH "The folder of LLVM: include/clang-c and libclang")
  find_library(libclang NAMES clang libclang HINTS "${SCFA_LLVM_ROOT}/lib" NO_CACHE REQUIRED)
  scfa_tool_program(scfa_argorder_scan FOR "finds calls whose arguments stand in another order than in the game"
    LIBRARY_INCLUDES "${SCFA_LLVM_ROOT}/include" SOURCES ArgOrderScan.cpp)
  target_link_libraries(scfa_argorder_scan PRIVATE "${libclang}")
endfunction()
scfa_add_argorder_scan()
