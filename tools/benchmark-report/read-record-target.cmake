include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Builds the reader and writer of the read record, shared by the reporter and the benchmark fixtures.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#states-and-events
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/target.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/deps/flatbuffers/record-schema.cmake")

function(scfa_benchmark_read_record)
  scfa_add_flatbuffers()
  set(generated "${CMAKE_CURRENT_BINARY_DIR}/benchmark-read-record")
  scfa_record_schema_header(benchmark_read_record_schema header
    SCHEMA "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/files-read-record.fbs" FOLDER "${generated}"
    BECAUSE "the writer and judge must share one record layout")
  scfa_target(benchmark_read_record KIND STATIC FOR "verifies the build read records before either side is judged"
    SOURCES "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/FilesReadRecord.cpp" "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/DeclaredKinds.cpp"
      "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/BuildStudyRecord.cpp"
      "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/PackageBuildRecipe.cpp" "${header}" EXCLUDE_FROM_ALL)
  target_include_directories(benchmark_read_record SYSTEM PRIVATE "${generated}")
  target_link_libraries(benchmark_read_record PRIVATE scfa_flatbuffers)
  add_dependencies(benchmark_read_record benchmark_read_record_schema)
  set_target_properties(benchmark_read_record PROPERTIES CXX_STANDARD 23 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF
    COMPILE_WARNING_AS_ERROR ON)
endfunction()
