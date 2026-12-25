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
scfa_ask_rules(broken "${root}" "")
if(broken)
  cmake_language(EXIT 1)
endif()
