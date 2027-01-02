# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Checks the environment of both launch modes for the game's build comparison.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#the-build-as-the-work
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/benchmark/build-subject.cmake")

if(DEFINED TEST_MISSING_RUNNER_WORKSPACE)
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/benchmark/admit-runner.cmake")
  set(CMAKE_HOST_WIN32 OFF)
  function(scfa_exit status)
    cmake_language(EXIT "${status}")
  endfunction()
  scfa_benchmark_admit_fork_runner()
  return()
endif()

function(scfa_jobs purpose out)
  set(${out} 1 PARENT_SCOPE)
endfunction()

function(scfa_note text)
endfunction()

function(scfa_make_benchmark_report out)
  set(${out} fixture-reporter PARENT_SCOPE)
endfunction()

function(scfa_run)
  if(NOT "${expected_mode}" IN_LIST ARGV)
    scfa_fault(benchmark-builds FOUND "the launch omitted ${expected_mode}"
      NEEDED "an explicit build study mode" NEXT "Check the build subject environment")
  endif()
  set_property(GLOBAL PROPERTY fixture_launch_observed ON)
endfunction()

function(scfa_show_answer)
endfunction()

function(check_build_study_mode sheet expected_mode)
  set(SCFA_HOST fixture)
  set(SCFA_DRY_RUN OFF)
  set(SCFA_ROOT "${CMAKE_CURRENT_LIST_DIR}/../..")
  set(benchmark_cases "")
  string(RANDOM LENGTH 12 suffix)
  set(work "$ENV{SCFA_BENCHMARK_TEST_SCRATCH}/subject-${suffix}")
  set_property(GLOBAL PROPERTY fixture_launch_observed OFF)
  scfa_benchmark_build_subject("${work}" dev 2 "" "${sheet}" OFF baseline candidate fixture)
  get_property(observed GLOBAL PROPERTY fixture_launch_observed)
  scfa_made("${work}")
  scfa_delete("${work}" IN "$ENV{SCFA_BENCHMARK_TEST_SCRATCH}" WHY "the build subject launch was checked")
  if(NOT observed)
    scfa_fault(benchmark-builds FOUND "the build study fixture never reached the launch"
      NEEDED "one invocation with ${expected_mode}" NEXT "Check the build subject launch")
  endif()
endfunction()

check_build_study_mode(OFF --unset=SCFA_BUILD_BENCHMARK_SHEET_ONLY)
check_build_study_mode(ON SCFA_BUILD_BENCHMARK_SHEET_ONLY=1)
