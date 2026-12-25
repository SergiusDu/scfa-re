# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The first line of each script and project of ours: the least CMake is the one that the project is released with, RELEASE of
# the row ALL cmake in cmake/settings/tools.cmake, and an older one stops here. So no other line asks which CMake runs.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#what-it-is-for
#
#   include("${CMAKE_CURRENT_LIST_DIR}/<path to>/base/least.cmake" NO_POLICY_SCOPE)
#
# NO_POLICY_SCOPE: else the policies of that release would end with this file. A module that others include says nothing of
# it, as its functions have the policies of who includes it.
file(READ "${CMAKE_CURRENT_LIST_DIR}/../settings/tools.cmake" _scfa_least)
string(REGEX MATCH "\nscfa_tool\\(ALL cmake RELEASE ([0-9.]+)" _scfa_least "${_scfa_least}")
cmake_minimum_required(VERSION ${CMAKE_MATCH_1})
unset(_scfa_least)
# No source here or in a dependency has a C++20 module. A dependency that is written for CMake 3.28 or later, as SDL3 is,
# would have its C++ files read for modules before each is compiled.
# https://cmake.org/cmake/help/latest/variable/CMAKE_CXX_SCAN_FOR_MODULES.html
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
