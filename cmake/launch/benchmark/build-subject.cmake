include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Lays out the two frozen build revisions and starts the paired runner on this machine.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#the-build-as-the-work
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../systems/benchmark/form-target.cmake")

function(_scfa_checkout_build_revision tree folder)
  # The projects being compared may use their own Git-based configure gates.
  # The private checkout has its own index and shares only the source repository's immutable objects.
  scfa_run(WHY "give the measured revision a checkout and index of its own"
    COMMAND "${CMAKE_COMMAND}" -E env GIT_ALLOW_PROTOCOL=file
      git clone --quiet --local --shared --no-checkout -- "${SCFA_ROOT}" "${folder}")
  scfa_run(WHY "materialize the exact frozen revision, including long paths and its declared line endings"
    COMMAND git -c core.longpaths=true -c core.autocrlf=false -C "${folder}" checkout --quiet --detach "${tree}")
endfunction()

function(_scfa_checkout_build_dependencies folder)
  scfa_run(WHY "populate the revision's declared dependency sources"
    COMMAND git -c core.longpaths=true -c core.autocrlf=false -C "${folder}" submodule update --init --recursive)
endfunction()

function(scfa_benchmark_build_subject output form pairs option sheet_only asked_by_commit baseline candidate frozen_sheet)
  scfa_benchmark_build_host(build_host)
  scfa_jobs(build jobs)
  scfa_note("Build benchmark ${form}: ${baseline} and ${candidate}; ${pairs} pairs with ${jobs} jobs per build.")
  if(SCFA_DRY_RUN)
    scfa_did("planned the build benchmark")
    return()
  endif()
  if(output STREQUAL "")
    string(TIMESTAMP now "%Y-%m-%d_%H-%M-%S")
    string(RANDOM LENGTH 6 suffix)
    if(DEFINED ENV{SCFA_BUILD_BENCHMARK_SCRATCH})
      set(output "$ENV{SCFA_BUILD_BENCHMARK_SCRATCH}/build-${now}-${suffix}")
    else()
      set(output "${SCFA_ROOT}/tmp/benchmark/build-${now}-${suffix}")
    endif()
  endif()
  if(EXISTS "${output}")
    scfa_refuse(benchmark "The build benchmark output already exists: ${output}")
  endif()
  set(machine "")
  cmake_host_system_information(RESULT description QUERY HOSTNAME OS_NAME OS_RELEASE PROCESSOR_DESCRIPTION)
  list(JOIN description ", " description)
  set(experiment "${output}")
  if(DEFINED ENV{SCFA_BUILD_BENCHMARK_MACHINE})
    set(machine "$ENV{SCFA_BUILD_BENCHMARK_MACHINE}")
  endif()
  if(asked_by_commit)
    scfa_ask(experiment WHY "the commit that carries this build benchmark's question" ENDS 0
      COMMAND git rev-parse HEAD WORKING_DIRECTORY "${SCFA_ROOT}" OUTPUT_STRIP_TRAILING_WHITESPACE)
  endif()
  if(machine STREQUAL "")
    set(machine "${description}")
  endif()
  file(MAKE_DIRECTORY "${output}")
  scfa_write("${output}/frozen-inputs.txt" CONTENT "${frozen_sheet}\n" WHY "show the frozen-input judgment beside the configured plan")
  set(difference_words ${ARGN})
  if(NOT difference_words)
    set(difference_words --differs sources)
  endif()
  scfa_note("Build writes depend on the selected recipes. The first build checks capacity before the second checkout. "
    "Scratch and receipts are in ${output}.")
  scfa_make_benchmark_report(program)
  set(sheet_environment --unset=SCFA_BUILD_BENCHMARK_SHEET_ONLY)
  if(sheet_only)
    set(sheet_environment "SCFA_BUILD_BENCHMARK_SHEET_ONLY=1")
  endif()
  scfa_run(WHY "run the build study with its frozen revisions and isolated working trees"
    COMMAND "${CMAKE_COMMAND}" -E env "SCFA_BUILD_BENCHMARK_HOST=${build_host}"
    "SCFA_BUILD_BENCHMARK_CASES=${benchmark_cases}"
    "SCFA_BUILD_BENCHMARK_EXPERIMENT=${experiment}" "SCFA_BUILD_BENCHMARK_MACHINE_DESCRIPTION=${description}" ${sheet_environment}
    "${program}" build-study "${CMAKE_COMMAND}" "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/build-preset.cmake" "${output}/study"
    "${form}" "${pairs}" "${jobs}" "${machine}" "${baseline}" "${candidate}" "${option}" "" "" "${SCFA_ROOT}" ${difference_words})
  if(NOT sheet_only AND NOT DEFINED ENV{SCFA_BUILD_BENCHMARK_MACHINE} AND NOT DEFINED ENV{SCFA_BUILD_BENCHMARK_PREFLIGHT})
    scfa_run_shown("" "${program}" "${output}/study/build-study.fb")
  endif()
  scfa_show_answer()
endfunction()
