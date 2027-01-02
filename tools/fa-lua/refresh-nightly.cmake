# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Refreshes data/fa-lua for the nightly release: clones FAForever/fa, merges its pull requests with
# tools/fa-lua/refresh.cmake, restores the commit's data/fa-lua when that fails, and writes the summary.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#
#   cmake -DFA=<where the clone of FAForever/fa stands> -P tools/fa-lua/refresh-nightly.cmake

# Engine addition: https://github.com/Draiget/scfa-re/issues/940
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/github/append-to-step-summary.cmake")
find_program(GIT git NO_CACHE REQUIRED)

cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH root)
cmake_path(GET root PARENT_PATH root)
if(NOT FA)
  scfa_fault(test-inputs FOUND "Say where FAF's Lua is: cmake -DFA=<clone of FAForever/fa> -P tools/fa-lua/refresh-nightly.cmake"
    NEEDED "the clone of FAForever/fa, or the folder to clone it into, by -DFA"
    NEXT "Say -DFA with a clone of FAForever/fa, or with the folder for it")
endif()

if(NOT EXISTS "${FA}")
  cmake_path(GET FA PARENT_PATH fa_parent)
  file(MAKE_DIRECTORY "${fa_parent}")
  scfa_run(WHY "the refresh merges FAF's pull requests onto FAF's branches"
    COMMAND "${GIT}" clone --quiet --filter=blob:none --no-checkout https://github.com/FAForever/fa.git "${FA}"
    WORKING_DIRECTORY "${root}")
endif()

scfa_ask(written WHY "whether the refresh wrote data/fa-lua"
  EACH_END_BECAUSE "0 and 3 both wrote what they could; every other end restores the commit's data/fa-lua below"
  COMMAND "${CMAKE_COMMAND}" "-DFA=${FA}" -P "${CMAKE_CURRENT_LIST_DIR}/refresh.cmake"
  WORKING_DIRECTORY "${root}" ERROR_VARIABLE complaints)
set(status "${written_END}")
set(log "${written}${complaints}")
scfa_write("${root}/refresh.log" CONTENT "${log}" WHY "a person reads there what the refresh said")
message(NOTICE "${log}")

# 3: written, with conflicts left out. Anything else failed, maybe half-way: the commit's data.
if(NOT status EQUAL 0 AND NOT status EQUAL 3)
  scfa_run(WHY "the builds use the commit's data/fa-lua when the refresh fails"
    COMMAND "${GIT}" checkout -- data/fa-lua WORKING_DIRECTORY "${root}")
  scfa_run(WHY "the builds use the commit's data/fa-lua when the refresh fails"
    COMMAND "${GIT}" clean -fdq -- data/fa-lua WORKING_DIRECTORY "${root}")
endif()

set(summary "### FAF Lua fixes (scfa-lua.nx2)\n```\n${log}```\n")
if(status EQUAL 3)
  string(APPEND summary "Merge conflicts: the files named above are left out for those FAF branches.\n")
elseif(NOT status EQUAL 0)
  string(APPEND summary "refresh.cmake failed (${status}): the builds use the commit's data/fa-lua.\n")
endif()
scfa_ask(differs WHY "whether data/fa-lua differs from the commit's"
  EACH_END_BECAUSE "1 means it differs, and the summary lists how"
  COMMAND "${GIT}" diff --quiet -- data/fa-lua WORKING_DIRECTORY "${root}")
scfa_ask(others WHY "the untracked files of data/fa-lua" ENDS 0
  COMMAND "${GIT}" ls-files --others --exclude-standard data/fa-lua WORKING_DIRECTORY "${root}")
if(differs_END EQUAL 0 AND others STREQUAL "")
  string(APPEND summary "Same as the commit's data/fa-lua.\n")
else()
  scfa_ask(stat WHY "how data/fa-lua differs from the commit's" ENDS 0
    COMMAND "${GIT}" diff --stat -- data/fa-lua WORKING_DIRECTORY "${root}")
  string(APPEND summary "Differs from the commit's data/fa-lua (run tools/fa-lua/refresh.cmake and commit it):\n```\n${stat}\n${others}\n```\n")
endif()
if(DEFINED ENV{GITHUB_STEP_SUMMARY} AND NOT "$ENV{GITHUB_STEP_SUMMARY}" STREQUAL "")
  scfa_append_to_step_summary("$ENV{GITHUB_STEP_SUMMARY}" "${summary}")
else()
  message(NOTICE "${summary}")
endif()
