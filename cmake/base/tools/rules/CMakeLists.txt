# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The program of the rules (rules.h), a project of its own: it needs a C++ compiler and nothing of what it checks, so it is
# there on a clean checkout and when the game is built for another system. cmake/cache/once/rules-program.cmake makes it.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
include("${CMAKE_CURRENT_LIST_DIR}/../../least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION}) # CMake looks for this very command
project(scfa_rules LANGUAGES CXX)
include("${CMAKE_CURRENT_LIST_DIR}/../program.cmake")
scfa_tool_program(rules FOR "says which files of the build break a rule"
  SOURCES main.cpp ends.cpp files.cpp forms.cpp judge.cpp least.cpp marks.cpp owners.cpp read.cpp rows.cpp sources.cpp uses.cpp
    ways.cpp)
