# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The first line of each script and project of ours: the least CMake is the one that the project is released with, RELEASE of
# the row ALL cmake in cmake/settings/tools.cmake, and an older one stops here. So no other line asks which CMake runs.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#what-it-is-for
#
#   include("${CMAKE_CURRENT_LIST_DIR}/<path to>/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
#
# From here on a variable that nobody has set stops the script or the configure: CMake would put in nothing, without a
# word. It looks only at files below the folder in which it was started, so a script that starts elsewhere stops here. One
# that has to be elsewhere, as the words of its caller are paths from there, gets the reason from that caller:
# -DSCFA_STARTS_ELSEWHERE=<why>.
#
# NO_POLICY_SCOPE, NO_DIAGNOSTIC_SCOPE: else both would end with this file. A module that others include says nothing of
# it, as its functions have the policies of who includes it.
file(READ "${CMAKE_CURRENT_LIST_DIR}/../settings/tools.cmake" _scfa_least)
string(REGEX MATCH "\nscfa_tool\\(ALL cmake RELEASE ([0-9.]+)" _scfa_least "${_scfa_least}")
cmake_minimum_required(VERSION ${CMAKE_MATCH_1})
unset(_scfa_least)
# What CMake warns of ends the run, in a script as in a configure. A newer CMake calls more things old and has policies that
# nobody has set yet: there it only warns, as a newer one stops nothing.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#old-ways
# Guard: BuildRules.WhatCMakeWarnsOfEndsTheRun in tests/launch/BuildRules.cpp
set(_scfa_least SEND_ERROR)
if(CMAKE_VERSION VERSION_GREATER CMAKE_MINIMUM_REQUIRED_VERSION)
  set(_scfa_least WARN)
endif()
cmake_diagnostic(SET CMD_AUTHOR ${_scfa_least} RECURSE) # with it what is deprecated, experimental, or for a whole folder
cmake_diagnostic(SET CMD_UNINITIALIZED SEND_ERROR)
if(DEFINED CMAKE_SCRIPT_MODE_FILE AND NOT DEFINED SCFA_STARTS_ELSEWHERE)
  cmake_path(SET _scfa_least NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..")
  cmake_path(IS_PREFIX CMAKE_CURRENT_BINARY_DIR "${_scfa_least}" _scfa_least) # in a script: where it started
  if(NOT _scfa_least)
    include("${CMAKE_CURRENT_LIST_DIR}/marks/fault.cmake")
    cmake_path(GET CMAKE_SCRIPT_MODE_FILE FILENAME _scfa_least)
    scfa_fault(script-place FOUND "${_scfa_least} was started outside the checkout" NEEDED "a start in the checkout"
      NEXT "Start it there; a step of a build or a test names that folder with WORKING_DIRECTORY")
  endif()
  unset(_scfa_least)
endif()
# No source here or in a dependency has a C++20 module. A dependency that is written for CMake 3.28 or later, as SDL3 is,
# would have its C++ files read for modules before each is compiled.
# https://cmake.org/cmake/help/latest/variable/CMAKE_CXX_SCAN_FOR_MODULES.html
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
