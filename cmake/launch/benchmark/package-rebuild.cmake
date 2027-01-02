include("${CMAKE_CURRENT_LIST_DIR}/../../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Reconstructs the builds of a package in a subprocess so a checkout or build failure leaves the package usable.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#the-build-in-every-other-benchmark
include("${CMAKE_CURRENT_LIST_DIR}/frozen-checkout.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/build-subject.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/package-digests.cmake")

# The reporter supplies these fields after verifying the package recipe.
set(frozen "${FROZEN}")
set(baseline "${BASELINE}")
set(candidate "${CANDIDATE}")
set(package_digest "${PACKAGE_DIGEST}")
set(option "${OPTION}")
file(READ "${PACKAGE}/builds.txt" identity)
set(fact "BUILD|package|digest|${package_digest}\n")
string(REPLACE "${fact}" "" original_identity "${identity}")
file(SHA256 "${PACKAGE}/baseline/build-products.txt" baseline_manifest)
file(SHA256 "${PACKAGE}/candidate/build-products.txt" candidate_manifest)
scfa_benchmark_package_identity(expected_digest "${original_identity}" "${baseline_manifest}" "${candidate_manifest}"
  "${frozen}" "${baseline}" "${candidate}" "${option}")
if(NOT identity STREQUAL "${original_identity}${fact}" OR NOT package_digest STREQUAL expected_digest)
  scfa_fault(benchmark-builds FOUND "the package identity or artifact manifests have changed"
    NEEDED "both build recipes from this package" NEXT "Prepare the package again")
endif()
foreach(side IN ITEMS baseline candidate)
  file(STRINGS "${PACKAGE}/${side}/build-products.txt" product LIMIT_COUNT 1)
  if(NOT product MATCHES "^([^	]+)	([0-9a-f]+)$")
    scfa_fault(benchmark-builds FOUND "the ${side} manifest does not identify its program"
      NEEDED "the packaged program and its digest" NEXT "Prepare the package again")
  endif()
  set(program_path "${CMAKE_MATCH_1}")
  set(program_digest "${CMAKE_MATCH_2}")
  cmake_path(GET program_path FILENAME program_name)
  file(SHA256 "${PACKAGE}/${side}/${program_name}" downloaded_digest)
  if(NOT program_digest STREQUAL downloaded_digest)
    scfa_fault(benchmark-builds FOUND "the ${side} packaged program does not match its digest"
      NEEDED "the original program from the build step" NEXT "Prepare the package again")
  endif()
endforeach()
foreach(side IN ITEMS baseline candidate)
  set(checkout "${SCRATCH}/${side}")
  _scfa_checkout_build_revision("${frozen}" "${checkout}")
  if(NOT "${${side}}" STREQUAL frozen)
    _scfa_lay_game("${checkout}" "${frozen}" "${${side}}")
  endif()
endforeach()
scfa_run(WHY "measure both release builds on the machine that measures the package" COMMAND "${CMAKE_COMMAND}" -E env
  "SCFA_BUILD_BENCHMARK_EXPERIMENT=${package_digest}" "SCFA_BUILD_BENCHMARK_MACHINE_DESCRIPTION=${HOST}"
  "${REPORT}" build-study "${CMAKE_COMMAND}" "${CMAKE_CURRENT_LIST_DIR}/build-preset.cmake" "${SCRATCH}/study"
  release 1 "${JOBS}" "${MACHINE}" "${baseline}" "${candidate}" "${option}"
  "${SCRATCH}/baseline" "${SCRATCH}/candidate" "${TARGET}" "release-${HOST}"
  "${PACKAGE}/baseline/build-products.txt" "${PACKAGE}/candidate/build-products.txt")
