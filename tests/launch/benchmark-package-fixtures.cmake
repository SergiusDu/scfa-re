include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Exercises the build benchmark's nine cases on two generated CMake projects and plants admission failures.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#the-build-as-the-work
include("${CMAKE_CURRENT_LIST_DIR}/parent-build-tools.cmake")
function(_scfa_package_build_fixtures)
  string(RANDOM LENGTH 10 suffix)
  set(work "$ENV{SCFA_BENCHMARK_TEST_SCRATCH}/package-fixture-${suffix}")
  set(source "${work}/source")
  set(binary "${work}/product")
  scfa_made("${work}")
  set(project [=[
cmake_minimum_required(VERSION 3.24)
project(tiny LANGUAGES CXX)
cmake_instrumentation(API_VERSION 1 DATA_VERSION 1.2 HOOKS postBuild)
add_executable(fixture main.cpp)
]=])
  scfa_name_tools_of_the_build(project)
  set(presets [=[{"version":3,"configurePresets":[{"name":"release","generator":"Ninja","binaryDir":"${sourceDir}/build"}]}]=])
  scfa_write("${source}/CMakeLists.txt" CONTENT "${project}" WHY "the package is a single executable")
  scfa_write("${source}/CMakePresets.json" CONTENT "${presets}" WHY "the package carries a release configure preset")
  scfa_write("${source}/main.cpp"
    CONTENT "int main() { return 0; }\n"
    WHY "the package control gives the same bytes in each checkout")
  scfa_run(WHY "configure the package fixture once" COMMAND "${CMAKE_COMMAND}" --preset release -S "${source}" -B "${binary}"
    WORKING_DIRECTORY "${source}")
  scfa_run(WHY "build the package fixture once" COMMAND "${CMAKE_COMMAND}" --build "${binary}" --parallel 2)
  load_cache("${binary}" READ_WITH_PREFIX fixture_ CMAKE_MAKE_PROGRAM)
  scfa_run(WHY "capture package digests through the Windows plan reader without a Windows measuring runner"
    COMMAND "${CMAKE_COMMAND}" -DPACKAGE_PRODUCTS=ON "-DNINJA=${fixture_CMAKE_MAKE_PROGRAM}" "-DBINARY=${binary}"
    "-DSOURCE=${source}" -DTARGET=fixture -DPROGRAM=fixture "-DREPORT=${REPORT}" -DPACKAGE_SYSTEM=Windows
    "-DOUTPUT=${work}/products.txt" -P "${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/benchmark/build-preset.cmake")
  set(primary [=[QUESTION|package fixture
WORK|library
BUILD|baseline|commit|same
BUILD|baseline|program|packaged
BUILD|baseline|sheet|sheet
BUILD|candidate|commit|same
BUILD|candidate|program|packaged
BUILD|candidate|sheet|sheet
BUILD|package|digest|fixture-package
MACHINE|fixture|fixture
MEASURED-ON|fixture
PAIR|part|baseline|1|1
PAIR|part|candidate|1|1
END|2
]=])
  foreach(case IN ITEMS same rebuild-fails digest-mismatch)
    set(candidate "${source}")
    if(NOT case STREQUAL "same")
      set(candidate "${work}/${case}-source")
      scfa_write("${candidate}/CMakeLists.txt" CONTENT "${project}" WHY "the worker builds the same target")
      scfa_write("${candidate}/CMakePresets.json" CONTENT "${presets}" WHY "the worker takes the release preset")
      if(case STREQUAL "rebuild-fails")
        set(changed "#error Planted worker compile failure\n")
      else()
        set(changed "int main() { return 1; }\n")
      endif()
      scfa_write("${candidate}/main.cpp" CONTENT "${changed}" WHY "the worker's independent build must fail verification")
    endif()
    scfa_ask(worker WHY "the worker must refuse before measuring a failed or different package rebuild" ENDS 0 1
      COMMAND "${CMAKE_COMMAND}" -E env SCFA_BUILD_BENCHMARK_EXPERIMENT=fixture-package
      "${REPORT}" build-study "${CMAKE_COMMAND}"
      "${RECIPE}" "${work}/${case}" release 1 2 fixture same same "" "${source}" "${candidate}" fixture release
      "${work}/products.txt" "${work}/products.txt")
    if((case STREQUAL "same" AND NOT worker_END EQUAL 0) OR
        (NOT case STREQUAL "same" AND NOT worker_END EQUAL 1))
      _scfa_require_build_fixture("the package worker returned the wrong status for ${case}: ${worker}")
    endif()
    scfa_write("${work}/${case}/result.txt" CONTENT "${primary}" WHY "the package's own result survives every build outcome")
    scfa_ask(answer WHY "the package report distinguishes the build outcome from the library result" ENDS 0 1
      COMMAND "${REPORT}" "${work}/${case}/result.txt")
    if((case STREQUAL "same" AND NOT answer_END EQUAL 0) OR
        (NOT case STREQUAL "same" AND NOT answer_END EQUAL 1))
      _scfa_require_build_fixture("the package returned the wrong status for ${case}")
    endif()
    if(NOT answer MATCHES "part +[+ ]*0[.]0 %[^\n]*not decided" OR NOT answer MATCHES "Package build cost" OR
        answer MATCHES "all, empty cache|configure again|one header")
      _scfa_require_build_fixture("the package and build families were conflated for ${case}")
    endif()
    scfa_run(WHY "the machine receipt proves that only the uncached pair was attempted"
      COMMAND "${VERIFY}" "${work}/${case}/build-result.fb" "package-${case}")
    if(case STREQUAL "same" AND NOT answer MATCHES "one machine gives no build verdict")
      _scfa_require_build_fixture("the exact rebuild control did not report its one observed pair")
    elseif(case STREQUAL "digest-mismatch" AND (NOT answer MATCHES "candidate differs from the package: executable" OR
        NOT answer MATCHES "candidate differs from the package: [^\n]*main[.]cpp[.](o|obj)" OR
        NOT answer MATCHES "candidate differs from the package: source:main[.]cpp"))
      _scfa_require_build_fixture("the package reported an incomplete artifact difference:\n${answer}")
    elseif(case STREQUAL "rebuild-fails" AND NOT answer MATCHES "machine[(]s[)]: .*exited")
      _scfa_require_build_fixture("the failed build did not leave an independent diagnostic")
    endif()
  endforeach()
  string(REPLACE "fixture-package" "wrong-package" unbound "${primary}")
  scfa_write("${work}/wrong-package/result.txt" CONTENT "${unbound}" WHY "the measurement belongs to a different package")
  file(COPY_FILE "${work}/same/build-result.fb" "${work}/wrong-package/build-result.fb")
  scfa_ask(wrong_answer WHY "a receipt cannot be borrowed from another package" ENDS 1
    COMMAND "${REPORT}" "${work}/wrong-package/result.txt")
  if(NOT wrong_answer MATCHES "no package build receipt" OR wrong_answer MATCHES "one machine gives no build verdict")
    _scfa_require_build_fixture("the report joined a receipt with a different package digest")
  endif()
  scfa_write("${work}/mixed/primary/result.txt" CONTENT "${primary}" WHY "a library receipt in a build report folder")
  file(COPY_FILE "${work}/same/build-result.fb" "${work}/mixed/primary/build-result.fb")
  scfa_run(WHY "plant a build receipt in a library report folder"
    COMMAND "${VERIFY}" write-build-summary-fixture "${work}/mixed/build/build-study.fb" control 1)
  scfa_ask(mixed_answer WHY "reporting rejects mixed receipt families" ENDS 0 1
    COMMAND "${REPORT}" "${work}/mixed" ERROR_VARIABLE mixed_error)
  if(NOT mixed_answer_END EQUAL 1 OR NOT mixed_error MATCHES "folder mixes build receipts")
    _scfa_require_build_fixture("the report joined build results with library results")
  endif()
  set(SCFA_ROOT "${CMAKE_CURRENT_LIST_DIR}/../..")
  cmake_path(NORMAL_PATH SCFA_ROOT)
  set(SCFA_HOST fixture)
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/steps.cmake")
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/benchmark/pairs.cmake")
  scfa_write("${work}/build-recipe.txt" CONTENT "SCFA-PACKAGE-BUILD 3\nnot-a-revision\nabc\ndef\nfixture-package\n"
    WHY "a legacy text recipe is not sufficient to start a rebuild")
  _scfa_measure_package_build("${work}" fixture fixture "${REPORT}")
  file(READ "${work}/build-command.log" failed_checkout)
  file(GLOB leftovers "${work}/package-study-*")
  if(NOT failed_checkout MATCHES "invalid or unsupported package build recipe" OR leftovers OR
      EXISTS "${work}/build-result.fb")
    _scfa_require_build_fixture("the launcher did not preserve the checkout fault and remove its scratch folder")
  endif()
  file(COPY_FILE "${work}/same/build-result.fb" "${work}/build-recipe.fb")
  _scfa_measure_package_build("${work}" fixture fixture "${REPORT}")
  file(READ "${work}/build-command.log" wrong_family)
  file(GLOB leftovers "${work}/package-study-*")
  if(NOT wrong_family MATCHES "invalid or unsupported package build recipe" OR leftovers OR
      EXISTS "${work}/build-result.fb")
    _scfa_require_build_fixture("a valid build receipt was accepted as a package recipe")
  endif()
  scfa_delete("${work}" IN "$ENV{SCFA_BENCHMARK_TEST_SCRATCH}" WHY "the generated package and the worker receipts were verified")
  message(STATUS "Package build control, failed rebuild and changed object fixtures passed")
endfunction()

