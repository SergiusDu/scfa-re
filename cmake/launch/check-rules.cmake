include("${CMAKE_CURRENT_LIST_DIR}/../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Fails when a file breaks a rule of the build. The first job of a pull request runs it, before anything is built:
#
#   cmake -P cmake/launch/check-rules.cmake
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
cmake_path(SET root NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..")
set(SCFA_ROOT "${root}") # whose files may be deleted: cmake/base/files/delete.cmake
include("${CMAKE_CURRENT_LIST_DIR}/../base/git-variables.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/rules.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/change.cmake")

set(page "docs/development/build/ARCHITECTURE_RULES.txt")
scfa_own_toolchain(toolchain "${root}")
scfa_ask_rules(broken "${root}" "${toolchain}" OFF "${root}/${page}")
if(broken)
  cmake_language(EXIT 1)
endif()
if(DEFINED ENV{GITHUB_ACTIONS})
  set(base HEAD^1) # the merge checkout's first parent
else()
  scfa_change_base(base)
endif()
scfa_ask(old_page WHY "whether the merge base has an architecture rule page" ENDS 0
  COMMAND git ls-tree --name-only "${base}" -- "${page}" WORKING_DIRECTORY "${root}")
if(NOT old_page STREQUAL "")
  scfa_ask(coverage WHY "whether any architecture rule lost protection" ENDS 0 1
    COMMAND git show "${base}:${page}"
    COMMAND "${SCFA_RULES_PROGRAM}" --compare-page "${root}" WORKING_DIRECTORY "${root}")
  if(NOT coverage_END EQUAL 0)
    scfa_fault(rule-coverage FOUND "${coverage}" NEEDED "the protection of the merge-base page"
      NEXT "Restore protection or document each exact change in the rule rows")
  endif()
endif()
