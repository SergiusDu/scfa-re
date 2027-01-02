# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Who makes the checker on this computer, for BuildRules.NoOtherCompilerMakesTheChecker:
#
#   cmake -DCASE=<case> -DBUILD=<parent build> -DWORK=<a folder of its own> -P tests/launch/no-pinned-compiler.cmake
#
#   right    the pinned compiler; the checker of the last configure is taken from the cache
#   none     no LLVM is pinned for this computer
#   missing  the toolchain file names a compiler that is not there, while another one lies in PATH
#   unasked  Windows' toolchain file, on any computer, before anybody has brought what it stands on
#
# It writes some kB, all of them into WORK.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/cache/once/rules-program.cmake")

cmake_path(SET root NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..")
set(toolchain "")
if(CASE STREQUAL "right")
  scfa_own_toolchain(toolchain "${root}")
  include("${CMAKE_CURRENT_LIST_DIR}/parent-build-tools.cmake")
  scfa_parent_build_tools(parent_tools "${BUILD}")
  foreach(argument IN LISTS parent_tools)
    if(argument MATCHES "^-DSCFA_MACOS_LLVM_ROOT=(.+)$")
      set(SCFA_MACOS_LLVM_ROOT "${CMAKE_MATCH_1}")
    endif()
  endforeach()
elseif(CASE STREQUAL "missing")
  set(toolchain "${WORK}/toolchain.cmake")
  scfa_write("${toolchain}" WHY "names a compiler that nobody has"
    CONTENT "set(CMAKE_C_COMPILER \"${WORK}/no-clang\")\nset(CMAKE_CXX_COMPILER \"${WORK}/no-clang++\")\n")
elseif(CASE STREQUAL "unasked")
  scfa_words_for_own_toolchain(words "${root}/cmake/base/toolchains/windows-clang-x64.cmake")
endif()
scfa_rules_program(program "${root}" "${WORK}/checker" "${toolchain}")
message(NOTICE "it went on with ${program}")
