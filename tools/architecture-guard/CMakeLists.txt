# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The rules shared by the host command and tests/launch.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION}) # CMake looks for this very command
if(NOT DEFINED PROJECT_NAME)
  project(scfa_architecture_guard LANGUAGES C CXX)
endif()
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/tools/program.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/tool-targets.cmake")
scfa_architecture_layers("${SCFA_ARCHITECTURE_YAML_INCLUDE}"
  "${SCFA_ARCHITECTURE_MARKDOWN_SOURCE}" "${SCFA_ARCHITECTURE_MARKDOWN_RELEASE}")

if(PROJECT_NAME STREQUAL "scfa_architecture_guard")
  scfa_tool_program(architecture-guard FOR "says which files of the build break a rule" SOURCES cli/main.cpp)
  scfa_architecture_options(architecture-guard)
  scfa_architecture_link(architecture-guard)
endif()
