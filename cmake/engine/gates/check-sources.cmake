# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
# Runs one check of a pull request: builds scfa_gates (cmake/engine/gates/Gates.cpp) on its own, in seconds and without any
# other part of the game, and starts it. The workflows and `scfa check` run the same line.
#
#   cmake -P cmake/engine/gates/check-sources.cmake platform-macros [<base> <head> | <file>]   the lines that <head> adds, or all
#   cmake -P cmake/engine/gates/check-sources.cmake nothrow-new [<base> <head> | <file>]
#   cmake -P cmake/engine/gates/check-sources.cmake shared-fields [<base> <head> | <file>]
#   cmake -P cmake/engine/gates/check-sources.cmake license-line [<file>]
#   cmake -P cmake/engine/gates/check-sources.cmake faf-game
#
# A <file> goes by its path from the root. The header of each check says what it refuses, and why.

# Engine addition: https://github.com/Draiget/scfa-re/issues/941
include("${CMAKE_CURRENT_LIST_DIR}/../../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cache/downloads.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../deps/host-check-program.cmake")

cmake_path(SET ROOT NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../../..")
set(BUILD "${ROOT}/build/gates-tool")

# FAF's branches whose game people play or are about to, and where their version stands.
set(FAF_BRANCHES develop deploy/fafdevelop deploy/fafbeta deploy/faf)
set(FAF_FILE "https://raw.githubusercontent.com/FAForever/fa/<branch>/mod_info.lua")

# The words after this script's name.
set(words "")
set(own FALSE)
math(EXPR last "${CMAKE_ARGC} - 1")
foreach(at RANGE ${last})
  if(own)
    list(APPEND words "${CMAKE_ARGV${at}}")
  else()
    cmake_path(GET CMAKE_ARGV${at} FILENAME name)
    if(name STREQUAL "check-sources.cmake")
      set(own TRUE)
    endif()
  endif()
endforeach()
list(POP_FRONT words check)
list(LENGTH words count)

set(options "root=${ROOT}")
if("${check}" MATCHES "^(platform-macros|nothrow-new|shared-fields)$" AND count EQUAL 2)
  list(GET words 0 base)
  list(GET words 1 head)
  list(APPEND options "base=${base}" "head=${head}")
elseif("${check}" MATCHES "^(platform-macros|nothrow-new|shared-fields|license-line)$" AND count LESS 2)
  if(count)
    file(TO_CMAKE_PATH "${words}" file)
    list(APPEND options "file=${file}")
  endif()
elseif(NOT "${check}" STREQUAL "faf-game" OR count)
  scfa_fault(program-end FOUND "There is no check '${check}' with ${count} words"
    NEEDED "a source check and its required inputs" NEXT "Use one of the command forms at the top of this file")
endif()

scfa_small_tool(program scfa_gates cmake/engine/gates "${BUILD}")

if(check STREQUAL "faf-game")
  set(rows "")
  foreach(branch IN LISTS FAF_BRANCHES)
    string(REPLACE "<branch>" "${branch}" url "${FAF_FILE}")
    string(REPLACE "/" "-" name "${branch}")
    scfa_newest_file(file "${url}" "${BUILD}/faf-${name}.lua")
    string(APPEND rows "${branch}=${file}\n")
  endforeach()
  scfa_write("${BUILD}/faf-branches.txt" CONTENT "${rows}end\n" WHY "the FAF gate reads the branch results")
  list(APPEND options "branches=${BUILD}/faf-branches.txt")
endif()

scfa_run(WHY "checking ${check}" COMMAND "${program}" "${check}" ${options})
