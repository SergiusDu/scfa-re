# The reader of the performance recordings that the game writes, and its command line, which `scfa telemetry` starts.
# It is a project of its own for that command (Build.cmake), and a part of the engine's build for the checks of a pull
# request: there tests/performance_recording/CMakeLists.txt adds this folder, and registers its tests.
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/ScfaPolicy.cmake" NO_POLICY_SCOPE)
cmake_minimum_required(VERSION ${_scfa_release})
set(_scfa_performance_alone OFF)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(_scfa_performance_alone ON)
endif()
project(ScfaPerformanceRecording LANGUAGES CXX)

get_filename_component(_scfa_root "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
if(_scfa_performance_alone)
  list(APPEND CMAKE_MODULE_PATH "${_scfa_root}/cmake")
  include(ScfaPlatform)
endif()

include("${CMAKE_CURRENT_LIST_DIR}/sources.cmake")
set(_scfa_reader_sources ${SCFA_PERFORMANCE_READER_SOURCES})
list(TRANSFORM _scfa_reader_sources PREPEND "${_scfa_root}/")
add_library(scfa_performance_inspector STATIC ${_scfa_reader_sources})
target_compile_features(scfa_performance_inspector PUBLIC cxx_std_23)
target_include_directories(scfa_performance_inspector PUBLIC "${_scfa_root}/src" "${CMAKE_CURRENT_LIST_DIR}")

# The performance recording's schema: the inspector reads what the game writes, so both sides share the one layout
# (cmake/ScfaPerformanceRecordingSchema.cmake).
include("${_scfa_root}/cmake/ScfaPerformanceRecordingSchema.cmake")
scfa_performance_recording_schema(scfa_performance_inspector)

if(SCFA_PLATFORM_WINDOWS)
  set(_scfa_process "${_scfa_root}/src/platform/windows/ProcessWindows.cpp")
else()
  set(_scfa_process "${_scfa_root}/src/platform/posix/ProcessPosix.cpp")
endif()
add_executable(scfa_performance_recording adapters/command/Main.cpp "${_scfa_process}"
  "${_scfa_root}/src/update/Utf8Path.cpp")
target_link_libraries(scfa_performance_recording PRIVATE scfa_performance_inspector)
scfa_performance_recording_schema(scfa_performance_recording)
if(SCFA_PLATFORM_WINDOWS)
  target_link_libraries(scfa_performance_recording PRIVATE ole32 shell32)
endif()

if(NOT _scfa_performance_alone)
  # The settings and warnings of each program in the engine's build (cmake/ScfaCheckSettings.cmake).
  scfa_ours(scfa_performance_inspector scfa_performance_recording)
  foreach(_scfa_target IN ITEMS scfa_performance_inspector scfa_performance_recording)
    set_target_properties(${_scfa_target} PROPERTIES EXCLUDE_FROM_ALL ON FOLDER "Tools")
    target_link_libraries(${_scfa_target} PRIVATE scfa_codegen)
    if(SCFA_PLATFORM_WINDOWS) # the engine's build takes /EHsc away, and the reader reports a bad file by throwing
      target_compile_options(${_scfa_target} PRIVATE /EHsc)
    endif()
  endforeach()
endif()
