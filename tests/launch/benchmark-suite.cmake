include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Runs the benchmark's isolated launch and evidence fixtures.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#states-and-events

function(scfa_register_build_benchmark_suite checkout)
  file(RELATIVE_PATH checkout_from_project "${PROJECT_SOURCE_DIR}" "${checkout}")
  if(NOT checkout_from_project STREQUAL "")
    string(APPEND checkout_from_project "/")
  endif()
  set(recipe "${checkout}/cmake/launch/benchmark/build-preset.cmake")
  set(linker DEFAULT) # the compiler's own choice, as in the build
  if(CMAKE_CXX_COMPILER_LINKER_ID STREQUAL "LLD")
    set(linker LLD)
  endif()
  scfa_test_script(build_benchmark_suite LABEL Launch
    BREAKS "the benchmark admits a planted fault or loses a build fixture"
    CMAKE -DCASE=suite "-DRECIPE=${recipe}" "-DSUITE_SCRATCH_PARENT=${PROJECT_BINARY_DIR}"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/build-benchmark.cmake"
    ENVIRONMENT "SCFA_BENCHMARK_FIXTURE_REPORT=set:$<TARGET_FILE:benchmark_report>"
      "SCFA_BENCHMARK_FIXTURE_VERIFY=set:$<TARGET_FILE:benchmark_build_evidence_tests>"
      "CC=set:${CMAKE_C_COMPILER}" "CXX=set:${CMAKE_CXX_COMPILER}" "SCFA_LINKER_TYPE_OF_THE_BUILD=set:${linker}"
    NEEDS benchmark_report benchmark_build_evidence_tests "${recipe}"
    READS "${checkout_from_project}cmake" "${checkout_from_project}tests/launch"
      "${checkout_from_project}tools/benchmark-report"
      "${checkout_from_project}docs/development/build/proof/benchmarking-two-builds.md")
  set_tests_properties(build_benchmark_suite PROPERTIES WORKING_DIRECTORY "${checkout}")
endfunction()

function(_scfa_run_build_benchmark_fixture case_name)
  if(case_name STREQUAL "watch")
    _scfa_benchmark_watch_fixture("")
  elseif(case_name MATCHES "^watch-(x64|x86)$")
    _scfa_benchmark_watch_fixture("${CMAKE_MATCH_1}")
  elseif(case_name STREQUAL "watch-partial")
    cmake_path(SET SCFA_ROOT NORMALIZE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../..")
    include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/benchmark-run-cohorts.cmake")
    _scfa_benchmark_partial_cohorts_fixture()
  elseif(case_name MATCHES "^discover-(empty|unavailable|unique|ambiguous)$")
    set(observation "${CMAKE_MATCH_1}")
    cmake_path(SET SCFA_ROOT NORMALIZE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../..")
    include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/benchmark-run-discovery.cmake")
    _scfa_benchmark_discovery_fixture("${observation}")
  elseif(case_name STREQUAL "source-admission")
    _scfa_benchmark_source_admission_fixture()
  elseif(case_name STREQUAL "fork-admission")
    _scfa_benchmark_fork_admission_fixture()
  elseif(case_name STREQUAL "runner-admission")
    _scfa_benchmark_runner_admission_fixture()
  elseif(case_name STREQUAL "admission-rows")
    _scfa_benchmark_admission_rows_fixture()
  elseif(case_name MATCHES "^package-product(-(different|retargeted))?$")
    string(REGEX REPLACE "^package-product-?" "" product_case "${case_name}")
    cmake_path(SET SCFA_ROOT NORMALIZE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../..")
    include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/benchmark-package-product.cmake")
    _scfa_benchmark_package_product_fixture("${product_case}")
  elseif(case_name MATCHES "^(report-control|report-unmeasured|arguments|dyndep-plan)$")
    _scfa_benchmark_command_fixture("${case_name}")
  else()
    _scfa_build_benchmark_fixture("${case_name}")
  endif()
endfunction()

function(_scfa_build_benchmark_suite)
  if(NOT DEFINED REPORT OR NOT DEFINED RECIPE OR NOT DEFINED VERIFY OR NOT DEFINED ENV{SCFA_BENCHMARK_TEST_SCRATCH})
    _scfa_require_build_fixture("the suite needs REPORT, RECIPE, VERIFY and RAM-backed SCFA_BENCHMARK_TEST_SCRATCH")
  endif()
  scfa_run(WHY "the build evidence reader rejects planted state and clock faults"
    COMMAND "${CMAKE_COMMAND}" -E env
      "ProgramFiles=fixture-programs" "ProgramFiles(x86)=fixture-programs-x86"
      "ProgramW6432=fixture-programs-x64" "ProgramData=fixture-program-data" PROCESSOR_ARCHITECTURE=fixture-processor
      SCFA_BENCHMARK_TEST_WINDOWS_ENVIRONMENT=1 "${VERIFY}")
  string(RANDOM LENGTH 12 seal_suffix)
  set(seal "$ENV{SCFA_BENCHMARK_TEST_SCRATCH}/executable-seal-${seal_suffix}")
  scfa_run(WHY "unchanged package executables pass the launch digest check"
    COMMAND "${CMAKE_COMMAND}" "-DWORK=${seal}/control" -DCASE=package-control
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/benchmark-options.cmake")
  scfa_ask(changed_program WHY "a replaced executable must fail the same digest check before launch" ENDS 1
    COMMAND "${CMAKE_COMMAND}" "-DWORK=${seal}/replacement" -DCASE=package-replaced-program
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/benchmark-options.cmake" ERROR_VARIABLE seal_refusal)
  scfa_made("${seal}")
  scfa_delete("${seal}" IN "$ENV{SCFA_BENCHMARK_TEST_SCRATCH}" WHY "both executable digest plants were checked")
  scfa_run(WHY "the package uses the configured product when the display sheet names another executable"
    COMMAND "${CMAKE_COMMAND}" -DCASE=package-product "-DREPORT=${REPORT}"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/build-benchmark.cmake")
  scfa_ask(different_product WHY "different configured product paths prevent package admission" ENDS 1
    COMMAND "${CMAKE_COMMAND}" -DCASE=package-product-different -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/build-benchmark.cmake"
    ERROR_VARIABLE different_product_reason)
  if(NOT different_product_reason MATCHES "configured product paths differ")
    _scfa_require_build_fixture("the mismatched package product was refused for the wrong reason")
  endif()
  scfa_ask(retargeted_product WHY "an agreed path cannot change on both sides after the package plan was admitted" ENDS 1
    COMMAND "${CMAKE_COMMAND}" -DCASE=package-product-retargeted -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/build-benchmark.cmake"
    ERROR_VARIABLE retargeted_product_reason)
  if(NOT retargeted_product_reason MATCHES "the admitted product path changed")
    _scfa_require_build_fixture("the retargeted package product was refused for the wrong reason")
  endif()
  scfa_run(WHY "watch exercises a simulated run API in its own process"
    COMMAND "${CMAKE_COMMAND}" -DCASE=watch -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/build-benchmark.cmake")
  foreach(processor IN ITEMS x64 x86)
    scfa_run(WHY "watch downloads only the processor cohort that the question requested"
      COMMAND "${CMAKE_COMMAND}" "-DCASE=watch-${processor}" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/build-benchmark.cmake")
  endforeach()
  scfa_run(WHY "an incomplete Windows cohort keeps the other cohort visible"
    COMMAND "${CMAKE_COMMAND}" -DCASE=watch-partial -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/build-benchmark.cmake")
  foreach(observation IN ITEMS empty unavailable unique ambiguous)
    scfa_run(WHY "discovery waits only after a unique run is known"
      COMMAND "${CMAKE_COMMAND}" "-DCASE=discover-${observation}" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/build-benchmark.cmake")
  endforeach()
  scfa_run(WHY "source admission uses a made-up Git repository in its own process"
    COMMAND "${CMAKE_COMMAND}" -DCASE=source-admission -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/build-benchmark.cmake")
  scfa_run(WHY "frozen differences are judged against a bare repository before configuring either side"
    COMMAND "${CMAKE_COMMAND}" "-DREPORT=${REPORT}" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/frozen-build-inputs.cmake")
  scfa_run(WHY "the carrier admits only pair counts that the game benchmark can schedule"
    COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/benchmark-question-pairs.cmake")
  scfa_run(WHY "packaged rebuilds use a verified recipe before starting a worker"
    COMMAND "${CMAKE_COMMAND}" "-DREPORT=${REPORT}" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/benchmark-package-recipe.cmake")
  scfa_run(WHY "an explicit form reaches its own fork runner even on a different host"
    COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/benchmark-target-routing.cmake")
  scfa_run(WHY "both build subject launch modes supply their own sheet setting"
    COMMAND "${CMAKE_COMMAND}" -E env SCFA_BUILD_BENCHMARK_PREFLIGHT=1 "${CMAKE_COMMAND}"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/benchmark-build-subject.cmake")
  scfa_ask(missing_workspace WHY "an unset runner workspace stops before a disk probe" ENDS 2
    COMMAND "${CMAKE_COMMAND}" -E env --unset=GITHUB_WORKSPACE "${CMAKE_COMMAND}" -DTEST_MISSING_RUNNER_WORKSPACE=ON
    -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/benchmark-build-subject.cmake" ERROR_VARIABLE workspace_refusal)
  if(NOT workspace_refusal MATCHES "STOP P3 runner-workspace both GITHUB_WORKSPACE" OR
      NOT workspace_refusal MATCHES "programs_started=0" OR workspace_refusal MATCHES "uninitialized")
    _scfa_require_build_fixture("the missing runner workspace was not refused before probing disk: ${workspace_refusal}")
  endif()
  scfa_ask(missing_recorder WHY "link evidence with no writer refuses before invoking a linker" ENDS 1
    COMMAND "${CMAKE_COMMAND}" -E env --unset=SCFA_LINK_READ_RECORD_WRITER SCFA_BUILD_CAPTURE_LINK_READS=1
    "${CMAKE_COMMAND}" -DREAD_LINK_FORMAT=windows
    -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../cmake/launch/benchmark/link-read-inputs.cmake" --
    "${CMAKE_COMMAND}" -E false -o fixture.exe ERROR_VARIABLE recorder_refusal)
  if(NOT recorder_refusal MATCHES "no host link record writer" OR recorder_refusal MATCHES "uninitialized|program-end:")
    _scfa_require_build_fixture("a missing link record writer did not stop the linker: ${recorder_refusal}")
  endif()
  scfa_run(WHY "configured declared differences compare each dependency action"
    COMMAND "${CMAKE_COMMAND}" "-DREPORT=${REPORT}" "-DVERIFY=${VERIFY}"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/declared-action-settings.cmake")
  scfa_run(WHY "fork admission exercises a simulated fork API in its own process"
    COMMAND "${CMAKE_COMMAND}" -DCASE=fork-admission -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/build-benchmark.cmake")
  _scfa_benchmark_runner_admission_fixture()
  _scfa_benchmark_admission_rows_fixture()
  foreach(fixture IN ITEMS arguments report-control report-unmeasured dyndep-plan equal extra-source without-cache without-baseline-cache different-product without-form
      configure-fails build-fails starts-test starts-product starts-built-test scripted-built-test mentions-test preset-jobs
      defaults prepared-configure download clone-https clone-local
      preset-environment preset-condition disk retry-success retry-fails command-exit repeats unresolved-command env-command-path shell-command
      configure-outside reconfigure-cache preset-file-dir preset-inherited-environment llvm-root cache-log older-revision header-fanout
      instrumented-plan instrumented instrumented-test instrumented-built-test instrumented-build-gate
      option-ignored sheet-difference source-without-object)
    _scfa_run_build_benchmark_fixture("${fixture}")
  endforeach()
  _scfa_package_build_fixtures()
  message(STATUS "Build benchmark evidence and launch fixtures passed")
endfunction()

function(_scfa_run_build_benchmark_suite_in_scratch)
  if(DEFINED ENV{SCFA_BENCHMARK_TEST_SCRATCH})
    set(SUITE_SCRATCH_PARENT "$ENV{SCFA_BENCHMARK_TEST_SCRATCH}")
  endif()
  if(NOT IS_DIRECTORY "${SUITE_SCRATCH_PARENT}")
    _scfa_require_build_fixture("the suite scratch parent does not exist")
  endif()
  string(RANDOM LENGTH 12 suffix)
  set(work "${SUITE_SCRATCH_PARENT}/build-benchmark-suite-${suffix}")
  file(MAKE_DIRECTORY "${work}")
  set(input /dev/null)
  if(CMAKE_HOST_WIN32)
    set(input NUL)
  endif()
  scfa_ask(suite WHY "capture the suite's exit so its scratch is removed even when a fixture fails"
    EACH_END_BECAUSE "scratch is cleared before the suite verdict is checked"
    COMMAND "${CMAKE_COMMAND}" -E env "SCFA_BENCHMARK_TEST_SCRATCH=${work}" "TMPDIR=${work}" "TMP=${work}" "TEMP=${work}"
    "${CMAKE_COMMAND}" -DCASE=suite "-DREPORT=${REPORT}" "-DVERIFY=${VERIFY}" "-DRECIPE=${RECIPE}"
    -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/build-benchmark.cmake" INPUT_FILE "${input}" ERROR_VARIABLE errors)
  scfa_made("${work}")
  scfa_delete("${work}" IN "${SUITE_SCRATCH_PARENT}" WHY "remove the fixture sources, build copies and receipts")
  if(NOT suite_END STREQUAL "0")
    _scfa_require_build_fixture("the registered suite exited ${suite_END}\n${suite}\n${errors}")
  endif()
  message("${suite}")
endfunction()

function(_scfa_start_build_benchmark_suite)
  if(NOT DEFINED REPORT AND DEFINED ENV{SCFA_BENCHMARK_FIXTURE_REPORT})
    set(REPORT "$ENV{SCFA_BENCHMARK_FIXTURE_REPORT}")
  endif()
  if(NOT DEFINED VERIFY AND DEFINED ENV{SCFA_BENCHMARK_FIXTURE_VERIFY})
    set(VERIFY "$ENV{SCFA_BENCHMARK_FIXTURE_VERIFY}")
  endif()
  if(DEFINED SUITE_SCRATCH_PARENT)
    _scfa_run_build_benchmark_suite_in_scratch()
  else()
    _scfa_build_benchmark_suite()
  endif()
endfunction()
