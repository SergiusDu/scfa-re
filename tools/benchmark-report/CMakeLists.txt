# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The program that judges what `scfa benchmark` measured: a project of its own, as it needs nothing of the game.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION}) # CMake looks for this very command
project(scfa_benchmark_report LANGUAGES CXX)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/tools/program.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/read-record-target.cmake")
scfa_benchmark_read_record()
function(scfa_benchmark_report_targets)
  set(build_read_sources BuildReadEvidence.cpp BuildReadSources.cpp LinkReadInputs.cpp ../../src/online/Json.cpp)
  if(WIN32)
    set(build_process BuildProcessWindows.cpp)
    set(build_resources BenchmarkLongPaths.rc)
  else()
    set(build_process BuildProcess.cpp)
    set(build_resources "")
  endif()
  scfa_tool_program(benchmark_report THREADS FOR "says in what two builds differ, and whether the candidate is faster"
    INCLUDES ../../src
    SOURCES BuildEvidence.cpp ${build_process} ${build_resources} ${build_read_sources} BuildStudy.cpp BuildStudyResult.cpp BuildWorkspace.cpp BuiltProgram.cpp
      ClangSettingMeanings.cpp ConfiguredActionWords.cpp DriverAnswers.cpp FilesRead.cpp FrozenBuildPreflight.cpp main.cpp PairedRatio.cpp MachineCode.cpp
      PackageBuildCommands.cpp ProgramCommands.cpp ResultClosure.cpp ResultFile.cpp SheetCommand.cpp SheetComparison.cpp
      ../project-rules/readers/read-build-text.cpp)

  scfa_tool_program(benchmark_build_evidence_tests THREADS FOR "checks build benchmark evidence and receipt admission"
    INCLUDES ../../src
    SOURCES BuildEvidenceTests.cpp BuildEvidence.cpp ${build_process} ${build_resources} ${build_read_sources} BuildStudy.cpp BuildStudyResult.cpp BuildWorkspace.cpp
      ClangSettingMeanings.cpp ConfiguredActionWords.cpp DriverAnswers.cpp FilesRead.cpp PairedRatio.cpp ProgramCommands.cpp ResultFile.cpp SheetComparison.cpp)
  if(WIN32)
    include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/platform.cmake")
    include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/options/settings.cmake")
    scfa_platform()
    string(TOUPPER "${SCFA_TARGET_ARCH}" windows_architecture)
    scfa_place(windows_tool_place WINDOWS "${windows_architecture}")
    scfa_setting_options(windows_api oldest-windows "${windows_tool_place}")
    target_compile_options(benchmark_report PRIVATE ${windows_api})
    target_compile_options(benchmark_build_evidence_tests PRIVATE ${windows_api})
  endif()
  target_link_libraries(benchmark_report PRIVATE benchmark_read_record)
  target_link_libraries(benchmark_build_evidence_tests PRIVATE benchmark_read_record)
endfunction()
scfa_benchmark_report_targets()
