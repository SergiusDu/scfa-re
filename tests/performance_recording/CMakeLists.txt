# The reader of the performance recordings (tools/performance), by itself and as `scfa telemetry` starts it: a change
# that breaks it turns a check red. Added from tests/CMakeLists.txt (Windows) and cmake/ScfaPosix.cmake (Linux,
# macOS, Android).

set(_scfa_performance "${PROJECT_SOURCE_DIR}/tools/performance")
add_subdirectory("${_scfa_performance}" "${CMAKE_BINARY_DIR}/performance-inspector")

add_executable(scfa_performance_recording_tests EXCLUDE_FROM_ALL RecordingTests.cpp)
target_link_libraries(scfa_performance_recording_tests PRIVATE scfa_performance_inspector)
scfa_performance_recording_schema(scfa_performance_recording_tests)
if(SCFA_PLATFORM_WINDOWS)
  target_compile_options(scfa_performance_recording_tests PRIVATE /EHsc)
endif()
set_target_properties(scfa_performance_recording_tests PROPERTIES FOLDER "Tests/Toolchain")
add_test(NAME performance_recording_inspector COMMAND scfa_performance_recording_tests)
add_test(NAME performance_recording_cli COMMAND "${CMAKE_COMMAND}"
  "-DINSPECTOR=$<TARGET_FILE:scfa_performance_recording>"
  "-DRECORDING_TESTS=$<TARGET_FILE:scfa_performance_recording_tests>" -P "${_scfa_performance}/CliTests.cmake")
# A recording that a player kept stays readable: FlatBuffers' own comparison refuses a field or a word of the schema that
# was taken out, moved or given another type since PR01 was published. Fields are only added, at the end of their table.
# FlatBuffers' compiler runs on the computer that builds, and a build for Android gets it ready made, as no target: the
# answer about two texts is the same on each system.
if(NOT SCFA_PLATFORM_ANDROID)
  add_test(NAME performance_recording_format COMMAND scfa_performance_flatc
    --conform "${CMAKE_CURRENT_SOURCE_DIR}/published/PR01.fbs"
    "${PROJECT_SOURCE_DIR}/src/moho/telemetry/PerformanceRecording.fbs")
  set_tests_properties(performance_recording_format PROPERTIES LABELS "Launch")
endif()
set_tests_properties(performance_recording_inspector performance_recording_cli PROPERTIES LABELS "Launch")
