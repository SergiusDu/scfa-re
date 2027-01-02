include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Exercises configured refusals and machine admission on a made-up dependency project.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#declared-differences
include("${CMAKE_CURRENT_LIST_DIR}/parent-build-tools.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")

function(_scfa_test_configured_build_differences)
  set(scratch "$ENV{SCFA_BENCHMARK_TEST_SCRATCH}")
  if(NOT IS_DIRECTORY "${scratch}" OR NOT DEFINED REPORT OR NOT EXISTS "${REPORT}" OR NOT DEFINED VERIFY OR NOT EXISTS "${VERIFY}")
    scfa_fault(benchmark-builds FOUND "the report executable or scratch directory is missing"
      NEEDED "a benchmark reporter, verifier and a RAM-backed directory" NEXT "Supply REPORT, VERIFY and SCFA_BENCHMARK_TEST_SCRATCH")
  endif()
  scfa_require_compiler_of_the_build()
  set(clang_driver "$ENV{CXX}")
  set(recipe "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../cmake/launch/benchmark/build-preset.cmake")
  string(RANDOM LENGTH 10 suffix)
  set(work "${scratch}/configured-differences-${suffix}")
  scfa_made("${work}")
  string(CONFIGURE [=[
{
  "version": 3,
  "configurePresets": [{"name":"dev","generator":"Ninja","binaryDir":"${sourceDir}/build",
    "cacheVariables":{"CMAKE_CXX_COMPILER":"@clang_driver@"}}],
  "buildPresets": [{"name":"dev","configurePreset":"dev","targets":["fixture"]}]
}
]=] presets @ONLY)
  set(sides baseline candidate)
  set(levels 2 3)
  foreach(side level IN ZIP_LISTS sides levels)
    scfa_write("${work}/${side}/CMakePresets.json" CONTENT "${presets}"
      WHY "both sides use the same Clang driver")
    set(project "cmake_minimum_required(VERSION 3.24)\nproject(fixture LANGUAGES CXX)\nadd_library(fixture_dependency STATIC dependency.cpp)\ntarget_compile_options(fixture_dependency PRIVATE -O${level})\nadd_executable(fixture main.cpp)\ntarget_link_libraries(fixture PRIVATE fixture_dependency)\n")
    scfa_name_tools_of_the_build(project)
    scfa_write("${work}/${side}/CMakeLists.txt" CONTENT "${project}"
      WHY "only the separately configured dependency uses the changed optimization level")
    scfa_write("${work}/${side}/dependency.cpp" CONTENT "int dependency() { return 1; }\n" WHY "same dependency source")
    scfa_write("${work}/${side}/main.cpp" CONTENT "int main() {}\n" WHY "same main source")
  endforeach()
  foreach(case IN ITEMS toolchain settings machine machine-admitted)
    set(kind settings:optimize)
    set(gate SCFA_BUILD_BENCHMARK_SHEET_ONLY=1)
    if(case STREQUAL "toolchain")
      set(kind toolchain)
    elseif(case STREQUAL "machine" OR case STREQUAL "machine-admitted")
      set(gate --unset=SCFA_BUILD_BENCHMARK_SHEET_ONLY)
    endif()
    if(case STREQUAL "machine-admitted")
      list(APPEND kind build-files)
    endif()
    set(errors "")
    scfa_ask(sheet WHY "the dependency's effective optimization must match the declaration" ENDS 0 1
      COMMAND "${CMAKE_COMMAND}" -E env ${gate}
      SCFA_BUILD_BENCHMARK_CASES=configure,reconfigure,uncached,empty,full,unchanged,source,header,link
      "${REPORT}" build-study "${CMAKE_COMMAND}" "${recipe}" "${work}/${case}-study" dev 2 2 fixture baseline candidate ""
      "${work}/baseline" "${work}/candidate" --differs ${kind} ERROR_VARIABLE errors)
    if(NOT sheet MATCHES "fixture_dependency[.]dir/dependency[.]cpp[.](o|obj) level: 2 -> 3"
        OR (NOT case STREQUAL "machine-admitted" AND EXISTS "${work}/${case}-study/build-study.fb")
        OR (case STREQUAL "toolchain" AND (NOT sheet_END EQUAL 1 OR NOT errors MATCHES "STOP P2 [^\n]*settings:optimize[^\n]*was not declared"))
        OR (case STREQUAL "settings" AND NOT sheet_END EQUAL 0)
        OR (case STREQUAL "machine" AND (NOT sheet_END EQUAL 1 OR NOT errors MATCHES "STOP P3[^\n]*CMakeLists[.]txt[^\n]*was not declared"))
        OR (case STREQUAL "machine-admitted" AND (NOT sheet_END EQUAL 1 OR NOT sheet MATCHES "Machine input admission verified")))
      scfa_fault(benchmark-builds FOUND "${case} exited ${sheet_END}: ${sheet}\n${errors}"
        NEEDED "the dependency setting is named, refused under toolchain, and admitted only for the declared sheet"
        NEXT "Check configured driver admission per action")
    endif()
    if(case STREQUAL "machine-admitted")
      scfa_run(WHY "the machine receipt and the build result prove that both fixture sides reached observation"
        COMMAND "${VERIFY}" machine-read-control "${work}/${case}-study")
    endif()
  endforeach()
  file(READ "${work}/candidate/CMakeLists.txt" candidate_project)
  scfa_write("${work}/candidate/CMakeLists.txt" CONTENT
    "${candidate_project}\ntarget_compile_definitions(fixture PRIVATE PLANTED_DEFINITION=1)\n"
    WHY "the candidate has an explicit definition")
  foreach(case IN ITEMS undeclared-definition declared-definition)
    set(kinds toolchain settings:optimize)
    if(case STREQUAL "declared-definition")
      list(APPEND kinds settings:definitions)
      set(expected 0)
    else()
      set(expected 1)
    endif()
    scfa_ask(sheet WHY "a changed definition belongs to settings even beside a toolchain declaration" ENDS 0 1
      COMMAND "${CMAKE_COMMAND}" -E env SCFA_BUILD_BENCHMARK_SHEET_ONLY=1
      "${REPORT}" build-study "${CMAKE_COMMAND}" "${recipe}" "${work}/${case}-study" dev 2 2 fixture baseline candidate ""
      "${work}/baseline" "${work}/candidate" --differs ${kinds} ERROR_VARIABLE errors)
    if(NOT sheet_END EQUAL expected OR NOT sheet MATCHES "PLANTED_DEFINITION=1"
        OR (expected EQUAL 1 AND NOT errors MATCHES "PLANTED_DEFINITION=1[^\n]*was not declared"))
      scfa_fault(benchmark-builds FOUND "${case} exited ${sheet_END}: ${sheet}\n${errors}"
        NEEDED "a changed definition is refused by name unless its settings kind is declared"
        NEXT "Check the configured command words")
    endif()
  endforeach()
  scfa_delete("${work}" IN "${scratch}" WHY "the configured comparison fixtures were checked")
  message(STATUS "Configured differences and machine read admission verified on the build fixture")
endfunction()

_scfa_test_configured_build_differences()
