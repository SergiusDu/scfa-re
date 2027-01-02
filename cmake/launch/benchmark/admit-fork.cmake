include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Fork facts and workflow syntax are checked before creating the commit that starts a run.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#states-and-events
include("${CMAKE_CURRENT_LIST_DIR}/admit-sources.cmake")

function(scfa_benchmark_fork_api out endpoint projection)
  set(response_filter "")
  if(NOT projection STREQUAL "")
    set(response_filter --jq "${projection}")
  endif()
  scfa_ask(response WHY "read the fork's state from GitHub" EACH_END_BECAUSE "an unavailable observation is handled by the caller"
    COMMAND gh api --hostname github.com --method GET "${endpoint}" ${response_filter} ERROR_QUIET)
  set(${out} "${response}" PARENT_SCOPE)
  set(${out}_END "${response_END}" PARENT_SCOPE)
endfunction()

function(scfa_benchmark_fork_identity out)
  scfa_benchmark_fork_api(login user .login)
  if(login_END STREQUAL "0" AND login MATCHES "^[A-Za-z0-9-]+$")
    set(${out} "${login}/scfa-re" PARENT_SCOPE)
  else()
    set(${out} "" PARENT_SCOPE)
  endif()
endfunction()

function(scfa_benchmark_admit_fork proof frozen)
  set(phase P1)
  set(fault_count 0)
  set(faults "")
  set(programs 1)
  set(reads 0)
  set(queue "")
  scfa_benchmark_fork_identity(fork)
  if(fork STREQUAL "")
    scfa_benchmark_record_fault(fork-login both github.com "no verified GitHub login" "an authenticated gh API client"
      "run gh auth login and verify gh api user")
  else()
    math(EXPR programs "${programs} + 1")
    scfa_benchmark_fork_api(repository "repos/${fork}" "")
    string(JSON parent ERROR_VARIABLE parent_error GET "${repository}" parent full_name)
    string(JSON archived ERROR_VARIABLE archived_error GET "${repository}" archived)
    string(JSON disabled ERROR_VARIABLE disabled_error GET "${repository}" disabled)
    string(JSON may_push ERROR_VARIABLE push_error GET "${repository}" permissions push)
    if(NOT repository_END STREQUAL "0" OR parent_error OR archived_error OR disabled_error OR push_error)
      scfa_benchmark_record_fault(fork-repository both "${fork}" "repository state or permissions unavailable" "a readable fork"
        "verify the fork exists and the token can inspect it")
    elseif(NOT parent STREQUAL "Draiget/scfa-re" OR archived OR disabled OR NOT may_push)
      scfa_benchmark_record_fault(fork-repository both "${fork}" "parent=${parent} archived=${archived} disabled=${disabled} push=${may_push}"
        "an active writable fork of Draiget/scfa-re" "use your active fork with push access")
    else()
      math(EXPR programs "${programs} + 2")
      scfa_benchmark_fork_api(actions "repos/${fork}/actions/permissions" .enabled)
      if(NOT actions_END STREQUAL "0" OR NOT actions STREQUAL "true")
        scfa_benchmark_record_fault(fork-actions both "${fork}" "Actions disabled or permissions unavailable" "enabled Actions"
          "enable Actions and verify the token can read Actions permissions")
      endif()
      scfa_benchmark_fork_api(queue "repos/${fork}/actions/runs?status=queued&per_page=1" .total_count)
      if(NOT queue_END STREQUAL "0" OR NOT queue MATCHES "^[0-9]+$")
        scfa_benchmark_record_fault(fork-queue both "${fork}" "queue unavailable" "a readable GitHub Actions queue"
          "verify the fork's Actions runs are accessible")
      endif()
    endif()
  endif()

  set(workflow .github/workflows/benchmark-in-fork.yml)
  find_program(actionlint actionlint NO_CACHE OPTIONAL)
  if(actionlint)
    scfa_tool_of(required_version ALL actionlint RELEASE)
    math(EXPR programs "${programs} + 1")
    scfa_ask(actionlint_banner WHY "identify the workflow checker before linting" EACH_END_BECAUSE "an unusable checker blocks admission"
      COMMAND "${actionlint}" -version ERROR_QUIET)
    set(reported_release "")
    if(actionlint_banner_END STREQUAL "0")
      string(REGEX MATCH "^[0-9]+[.][0-9]+[.][0-9]+[^\n]*" reported_release "${actionlint_banner}")
    endif()
    scfa_too_old(checker_fault ALL actionlint "${reported_release}" "actionlint" "scfa fetch")
    if(checker_fault)
      scfa_benchmark_record_fault(workflow both "${workflow}" "actionlint reported ${actionlint_banner}" "actionlint ${required_version} or newer"
        "install the pinned workflow checker")
    else()
      math(EXPR programs "${programs} + 2")
      scfa_ask(lint WHY "lint the exact workflow that the carrier commit will contain" EACH_END_BECAUSE "both Git and lint must pass"
        COMMAND git show "${frozen}:${workflow}"
        COMMAND "${actionlint}" -no-color -oneline -stdin-filename "${workflow}"
        -ignore "unexpected key \"cache-mode\" for \"(workflow|job)\" section" -
        WORKING_DIRECTORY "${SCFA_ROOT}" ERROR_VARIABLE diagnostics)
      list(GET lint_ENDS 0 read)
      if(read STREQUAL "0")
        set(reads 1)
      endif()
      if(NOT lint_ENDS STREQUAL "0;0")
        scfa_benchmark_record_fault(workflow both "${workflow}@${frozen}" "${lint} ${diagnostics} (exit ${lint_ENDS})"
          "a readable workflow accepted by actionlint" "fix and commit the workflow before publishing")
      endif()
    endif()
  else()
    scfa_benchmark_record_fault(workflow both "${workflow}" "actionlint unavailable" "the pinned workflow checker on PATH"
      "install actionlint from the project's tool settings")
  endif()
  foreach(field IN ITEMS fork queue reads programs faults fault_count)
    set(${proof}_${field} "${${field}}" PARENT_SCOPE)
  endforeach()
endfunction()
