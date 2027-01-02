include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Ends a command as cmake/launch/scfa.cmake does, after the work that CASE names: cmake -DCASE=<name> -P end-a-command.cmake. For
# the test BuildRules.ACommandThatSaysNothingOfItsWorkIsRefused in BuildRules.cpp beside it. It writes nothing.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
include("${CMAKE_CURRENT_LIST_DIR}/launcher.cmake")
cmake_path(SET SCFA_ROOT NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..")
set(SCFA_HOST linux-x64)
set(SCFA_DRY_RUN OFF)
set(SCFA_SHORT OFF)
unset(ENV{SCFA_PART_OF}) # the test itself may run in a part
include("${SCFA_ROOT}/cmake/launch/steps.cmake")

if(CASE STREQUAL "nothing in a dry run")
  set(SCFA_DRY_RUN ON)
elseif(CASE STREQUAL "nothing to do in a dry run")
  set(SCFA_DRY_RUN ON)
  scfa_did("nothing to delete")
elseif(CASE STREQUAL "one that did something")
  scfa_did("7 files")
elseif(CASE STREQUAL "one that answered")
  scfa_show_answer("shell python")
elseif(CASE STREQUAL "a part")
  set(ENV{SCFA_PART_OF} scripts)
  scfa_did("7 files")
elseif(CASE STREQUAL "a step with a log")
  scfa_try_logged(status linux-x64-dev-test "" cmake -E true)
elseif(CASE STREQUAL "a step that is only shown")
  scfa_try(status cmake -E true)
elseif(CASE MATCHES "^linters for (.*)$") # the files of the kind `shell`
  set(files "${CMAKE_MATCH_1}")
  include("${SCFA_ROOT}/cmake/launch/change.cmake")
  include("${SCFA_ROOT}/cmake/launch/lint.cmake")
  set(SCFA_DRY_RUN ON) # the linters themselves do not run, and nothing is fetched
  function(_scfa_lint_sort kinds unsettled all)
    _scfa_lint_read()
    set(${unsettled} "" PARENT_SCOPE)
    set(${kinds} "" PARENT_SCOPE)
    if(NOT files STREQUAL "none")
      set(${kinds} shell PARENT_SCOPE)
      set(SCFA_LINT_FILES_shell "${files}" PARENT_SCOPE)
    endif()
  endfunction()
  function(_scfa_lint_look_at_list clean) # it asks git for upstream's master, which not each checkout has
  endfunction()
  scfa_lint(right left_out)
  set(SCFA_DRY_RUN OFF)
elseif(CASE STREQUAL "a check whose part runs nothing")
  include("${SCFA_ROOT}/cmake/launch/commands/check.cmake")
  set(SCFA_CHECKS "${CMAKE_CURRENT_LIST_DIR}")
  set(SCFA_CHECK_JOB "")
  function(scfa_run_check_recipe) # what the file of a part gives: this one finds nothing to do on this computer
  endfunction()
  scfa_check_part(launcher) # a file that only sets names
endif()
scfa_say_what_was_done("test dev scripts")
message("it went on")
