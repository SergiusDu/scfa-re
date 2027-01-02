# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Checks the game benchmark's verified package recipe without building or running either product.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#the-build-in-every-other-benchmark
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/benchmark/package-digests.cmake")

string(REPEAT a 40 expected_frozen)
string(REPEAT b 40 expected_baseline)
string(REPEAT c 40 expected_candidate)
string(REPEAT d 64 expected_digest)
set(expected_option "optimize=-DNAME=two builds;a")

if(DEFINED PACKAGE)
  if(NOT FROZEN STREQUAL expected_frozen OR NOT BASELINE STREQUAL expected_baseline OR
     NOT CANDIDATE STREQUAL expected_candidate OR NOT PACKAGE_DIGEST STREQUAL expected_digest OR
     NOT OPTION STREQUAL expected_option OR NOT "$ENV{SCFA_RECIPE_FIXTURE}" STREQUAL "caller environment")
    scfa_fault(benchmark-builds FOUND "the rebuild worker received different package recipe fields"
      NEEDED "the exact original values, including the whole option override" NEXT "Check the recipe handoff")
  endif()
  scfa_write("${SCRATCH}/recipe-child-ran" CONTENT "verified\n" WHY "record that the fixture received the verified recipe")
  return()
endif()

string(RANDOM LENGTH 12 suffix)
set(work "$ENV{SCFA_BENCHMARK_TEST_SCRATCH}/recipe-${suffix}")
set(package "${work}/packaged sides")
set(recipe "${package}/build-recipe.fb")
set(scratch "${work}/worker")
scfa_made("${work}")
scfa_run(WHY "give the recipe and its worker separate fixture folders"
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${package}" "${scratch}")

scfa_run(WHY "write the same package recipe that the rebuild worker will read"
  COMMAND "${REPORT}" write-package-build-recipe "${package}" "${expected_frozen}" "${expected_baseline}"
    "${expected_candidate}" "${expected_digest}" "${expected_option}")
set(ENV{SCFA_RECIPE_FIXTURE} "caller environment")
scfa_run(WHY "verify the recipe and pass it to a made-up rebuild worker"
  COMMAND "${REPORT}" rebuild-package "${CMAKE_COMMAND}" "${CMAKE_CURRENT_LIST_DIR}/benchmark-package-recipe.cmake"
    "${CMAKE_CURRENT_LIST_DIR}/../.." "${package}" "${scratch}" fixture fixture 1 fixture)
if(NOT EXISTS "${scratch}/recipe-child-ran")
  scfa_fault(benchmark-builds FOUND "the recipe fixture never reached the rebuild worker"
    NEEDED "a successful round-trip of the verified record" NEXT "Check the recipe reader and launcher")
endif()
scfa_made("${scratch}/recipe-child-ran")
scfa_delete("${scratch}/recipe-child-ran" IN "${scratch}" WHY "observe whether a refused record starts the worker")
scfa_write("${work}/trailing.txt" CONTENT "a second record would be ambiguous"
  WHY "place one bounded trailer after the verified fixture record")
scfa_run(WHY "keep the recipe bytes and append the planted trailer"
  COMMAND "${CMAKE_COMMAND}" -E cat "${recipe}" "${work}/trailing.txt" OUTPUT_FILE "${work}/trailing.fb")
scfa_made("${recipe}")
scfa_replace(replaced "${work}" "${work}/trailing.fb" "${recipe}")
if(NOT replaced STREQUAL "0")
  scfa_fault(benchmark-builds FOUND "the recipe fixture could not place its trailing bytes"
    NEEDED "the planted record in the package folder" NEXT "Check the recipe fixture's scratch folder")
endif()
scfa_ask(refusal WHY "trailing bytes cannot be part of the verified package recipe" ENDS 0 1
  COMMAND "${REPORT}" rebuild-package "${CMAKE_COMMAND}" "${CMAKE_CURRENT_LIST_DIR}/benchmark-package-recipe.cmake"
    "${CMAKE_CURRENT_LIST_DIR}/../.." "${package}" "${scratch}" fixture fixture 1 fixture ERROR_VARIABLE reason)
if(NOT refusal_END EQUAL 1 OR NOT reason MATCHES "invalid or unsupported package build recipe"
    OR EXISTS "${scratch}/recipe-child-ran")
  scfa_fault(benchmark-builds FOUND "the worker was eligible with trailing recipe bytes: ${reason}"
    NEEDED "a recipe refusal before starting the worker" NEXT "Verify the entire size-prefixed record")
endif()

foreach(side IN ITEMS baseline candidate)
  scfa_write("${package}/${side}/product.fixture" CONTENT "${side} product\n"
    WHY "the real rebuild worker can check a packaged product without starting it")
endforeach()
file(SHA256 "${package}/baseline/product.fixture" product_digest)
foreach(side IN ITEMS baseline candidate)
  scfa_write("${package}/${side}/build-products.txt" CONTENT "product.fixture\t${product_digest}\n"
    WHY "the baseline digest is correct, but the candidate product differs")
  file(SHA256 "${package}/${side}/build-products.txt" manifest_${side})
endforeach()
set(identity "QUESTION|package recipe fixture\nWORK|library\n")
scfa_benchmark_package_identity(digest "${identity}" "${manifest_baseline}" "${manifest_candidate}"
  "${expected_frozen}" "${expected_baseline}" "${expected_candidate}" "${expected_option}")
scfa_write("${package}/builds.txt" CONTENT "${identity}BUILD|package|digest|${digest}\n"
  WHY "the real worker receives the expected binding to the build manifests")
scfa_run(WHY "seal the recipe for a package whose candidate executable differs"
  COMMAND "${REPORT}" write-package-build-recipe "${package}" "${expected_frozen}" "${expected_baseline}"
    "${expected_candidate}" "${digest}" "${expected_option}")
scfa_ask(refusal WHY "the real rebuild worker checks both executables before creating either checkout" ENDS 0 1
  COMMAND "${REPORT}" rebuild-package "${CMAKE_COMMAND}"
    "${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/benchmark/package-rebuild.cmake"
    "${work}/no-repository" "${package}" "${scratch}" fixture fixture 1 fixture ERROR_VARIABLE reason)
file(READ "${scratch}/package-worker.log" worker_output)
if(NOT refusal_END EQUAL 1 OR NOT worker_output MATCHES "candidate packaged program does not match its digest"
    OR EXISTS "${scratch}/baseline" OR EXISTS "${scratch}/candidate")
  scfa_fault(benchmark-builds FOUND "the packaged candidate was not refused before checkout: ${worker_output}${reason}"
    NEEDED "the candidate digest refusal with no checkouts" NEXT "Check the recipe and executable admission order")
endif()
scfa_delete("${work}" IN "$ENV{SCFA_BENCHMARK_TEST_SCRATCH}" WHY "the package recipe fixture is complete")
