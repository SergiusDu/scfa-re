# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1090
#
# The first line of the two scripts that bring the right CMake, and so have to run in an older one: cmake/launch/scfa.cmake
# and cmake/launch/job-tools.cmake. Every other file begins with least.cmake beside this one, or with nothing.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#states
#
#   include("${CMAKE_CURRENT_LIST_DIR}/<path to>/base/any-cmake.cmake" NO_POLICY_SCOPE)
#
# Sets _scfa_release to the right one.
file(READ "${CMAKE_CURRENT_LIST_DIR}/../settings/tools.cmake" _scfa_release)
string(REGEX MATCH "\nscfa_tool\\(ALL cmake RELEASE ([0-9.]+)" _scfa_release "${_scfa_release}")
set(_scfa_release "${CMAKE_MATCH_1}")
# The first number is the oldest CMake that has what cmake/cache/bring-tools.cmake calls.
cmake_policy(VERSION 3.22...${_scfa_release})
# For what these two reach: only here somebody asks which CMake runs.
if(CMAKE_VERSION VERSION_LESS _scfa_release)
  set_property(GLOBAL PROPERTY SCFA_OLDER_CMAKE ON)
endif()
