# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# One program of a build for another system, on its own, for the computer that builds: cmake/base/tools/made-for-this-computer.cmake
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION}) # CMake looks for this very command
project(ScfaMadeForThisComputer LANGUAGES CXX)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/tools/program.cmake")

scfa_tool_program(${SCFA_PROGRAM} THREADS FOR "${SCFA_PROGRAM_FOR}" SOURCES ${SCFA_PROGRAM_SOURCES}
  INCLUDES ${SCFA_PROGRAM_INCLUDES} LIBRARY_INCLUDES ${SCFA_PROGRAM_LIBRARY_INCLUDES})
