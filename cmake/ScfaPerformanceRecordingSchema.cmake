# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# The performance recording's schema (src/moho/telemetry/PerformanceRecording.fbs), made into C++ by the pinned
# FlatBuffers that tools/architecture-guard already takes (cmake/settings/tools.cmake, the flatbuffers row): one
# pin, and the folder is found the same way (scfa_library_folder, as architecture_guard_flatbuffers in
# tools/architecture-guard's PartLibraries.cmake). Nobody keeps the generated header; the schema compiler runs while
# the build runs, for the computer that builds.
include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/ScfaLibraryFolder.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/ScfaGlob.cmake")

# The recorder is closed: its inner headers, the generated header and FlatBuffers are for its own sources, its reader
# and their tests, and a file of any other part that includes one of them does not compile. The rest of the engine uses
# it by the public headers alone.
#
# The two lists stand inside the functions: this file is read once, by the folder that asks first, and a folder beside
# that one sees the functions but no variable of this file.

# scfa_performance_recording_schema(<target>)
#
# For a target that is the reader or a test of the two: all its sources stand inside. It gets the generated
# PerformanceRecording_generated.h and the FlatBuffers headers, and links nothing else. A second call on another
# target reuses the one schema compiler and the one generated header.
function(scfa_performance_recording_schema target)
  # The targets that stand inside with all their sources: the reader, its program and the tests of the two.
  set(_insiders scfa_performance_inspector scfa_performance_recording scfa_performance_recording_tests
    scfa_performance_reading_tests)
  if(NOT target IN_LIST _insiders)
    message(FATAL_ERROR
      "Performance recorder: ${target} is no reader of recordings and no test of it. "
      "Needed: the recorder stays closed to everything else, so that it can change. "
      "Next: use moho/telemetry/adapters/session/RecordingSession.h. A target of the engine that holds the recorder's sources calls "
      "scfa_performance_recording_inside.")
  endif()
  _scfa_performance_recording_header(_folders ${target})
  target_include_directories(${target} SYSTEM PRIVATE ${_folders})
  target_compile_definitions(${target} PRIVATE SCFA_PERFORMANCE_RECORDER_INSIDE)
endfunction()

# scfa_performance_recording_inside(<target>)
#
# For a target that holds the recorder among other parts of the engine: only its sources in src/moho/telemetry stand
# inside, each one that lies there. Before scfa_precompile, as the options of every single source.
#
# The header that starts and stops a recording opens for those and for the consumers alone. The simulation is none: a
# recording that it could ask for would make one player's computer compute another thing than the rest.
function(scfa_performance_recording_inside target)
  # Plain values for the whole engine: nothing in them starts, feeds or asks the recorder.
  set(_open core/reading/PerformanceReadingValues.h core/reading/ReadingAnonymization.h
    core/schedule/RecordingSampleSchedule.h)
  # Starts, feeds and asks the recorder.
  set(_for_consumers adapters/session/RecordingSession.h)
  # The sources outside the recorder that include such a header, each one (tests/launch/PerformanceRecorderGrantRules.cpp).
  set(_consumers moho/render/PerformancePanel.cpp)

  _scfa_performance_recording_header(_folders ${target})
  get_filename_component(_engine "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../src" ABSOLUTE)
  set(_recorder "${_engine}/moho/telemetry")
  # The simulation's sources, as both builds make them out: in the folder of this function, so nothing of it stays.
  include("${_engine}/sources.cmake")
  include("${_engine}/sim_sources.cmake")
  foreach(_source IN LISTS SCFA_SIM_SOURCES)
    if(_source IN_LIST _consumers OR _source MATCHES "^moho/telemetry/")
      message(FATAL_ERROR
        "Performance recorder: src/${_source} is a part of the simulation (src/sim_sources.cmake). "
        "Needed: what the simulation computes is the same with and without a recording. "
        "Next: take it out of _consumers in cmake/ScfaPerformanceRecordingSchema.cmake, or out of the simulation.")
    endif()
  endforeach()
  scfa_glob_pattern(_pattern "${_recorder}")
  file(GLOB_RECURSE _headers CONFIGURE_DEPENDS RELATIVE "${_recorder}" "${_pattern}/*.h" "${_pattern}/*.hpp" "${_pattern}/*.inl")
  foreach(_header IN LISTS _for_consumers)
    if(NOT _header IN_LIST _headers)
      message(FATAL_ERROR
        "Performance recorder: no src/moho/telemetry/${_header}. "
        "Needed: the header that starts a recording is known, so that the simulation cannot include it. "
        "Next: write its new path into _for_consumers of cmake/ScfaPerformanceRecordingSchema.cmake.")
    endif()
  endforeach()
  foreach(_header IN LISTS _headers)
    if(_header IN_LIST _open)
      continue()
    endif()
    if(_header IN_LIST _for_consumers)
      set(_macro SCFA_PERFORMANCE_RECORDER_CONSUMER)
      set(_needed "the simulation and every other part that is not in _consumers cannot start or ask a recording")
      set(_next "put the #ifndef, #error and #endif of ${_macro} back below its #pragma once.")
    else()
      set(_macro SCFA_PERFORMANCE_RECORDER_INSIDE)
      set(_needed "an inner header refuses code from outside the recorder, so that the recorder can change")
      string(CONCAT _next "copy the four lines at ${_macro} from format/layout/PerformanceRecordingFamily.h below its "
        "#pragma once. What the engine may use goes into adapters/session/RecordingSession.h.")
    endif()
    file(READ "${_recorder}/${_header}" _text)
    string(REPLACE "\r" "" _text "${_text}")
    # Nothing but comments before it: a condition around the lines would switch them off.
    if(NOT _text MATCHES "^(//[^\n]*\n)*#pragma once\n\n(//[^\n]*\n)*#ifndef ${_macro}\n#error \"[^\n]*\"\n#endif\n")
      message(FATAL_ERROR
        "Performance recorder: src/moho/telemetry/${_header} is open to the whole engine. "
        "Needed: ${_needed}. "
        "Next: ${_next}")
    endif()
  endforeach()

  set(_options -DSCFA_PERFORMANCE_RECORDER_INSIDE -DSCFA_PERFORMANCE_RECORDER_CONSUMER)
  string(STRIP "${CMAKE_INCLUDE_SYSTEM_FLAG_CXX}" _system) # -isystem, and -imsvc of clang-cl
  foreach(_folder IN LISTS _folders)
    list(APPEND _options "${_system}${_folder}")
  endforeach()
  get_target_property(_sources ${target} SOURCES)
  get_target_property(_from ${target} SOURCE_DIR)
  set(_inside 0)
  set(_without_grant ${_consumers})
  foreach(_source IN LISTS _sources)
    get_filename_component(_full "${_source}" ABSOLUTE BASE_DIR "${_from}")
    cmake_path(IS_PREFIX _recorder "${_full}" NORMALIZE _lies_inside)
    cmake_path(RELATIVE_PATH _full BASE_DIRECTORY "${_engine}" OUTPUT_VARIABLE _name)
    if(_lies_inside)
      set_property(SOURCE "${_full}" TARGET_DIRECTORY ${target} APPEND PROPERTY COMPILE_OPTIONS ${_options})
      math(EXPR _inside "${_inside} + 1")
    elseif(_name IN_LIST _consumers)
      set_property(SOURCE "${_full}" TARGET_DIRECTORY ${target} APPEND PROPERTY COMPILE_OPTIONS
        -DSCFA_PERFORMANCE_RECORDER_CONSUMER)
      list(REMOVE_ITEM _without_grant "${_name}")
    endif()
  endforeach()
  if(_inside EQUAL 0)
    message(FATAL_ERROR
      "Performance recorder: ${target} has no source in ${_recorder}. "
      "Needed: the recorder's sources are told from the engine's by their folder. "
      "Next: correct the folder in cmake/ScfaPerformanceRecordingSchema.cmake")
  endif()
  if(_without_grant)
    message(FATAL_ERROR
      "Performance recorder: ${target} has no source ${_without_grant}. "
      "Needed: a source that starts or asks a recording is known by its path from src. "
      "Next: correct _consumers in cmake/ScfaPerformanceRecordingSchema.cmake, or take the source out of it.")
  endif()
endfunction()

# Makes the schema compiler and the header once, lets <target> wait for it, and sets <out> to the two include folders.
function(_scfa_performance_recording_header out target)
  get_filename_component(_scfa_root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/.." ABSOLUTE)
  set(_schema "${_scfa_root}/src/moho/telemetry/PerformanceRecording.fbs")
  if(NOT EXISTS "${_schema}")
    message(FATAL_ERROR
      "Performance recording schema: no ${_schema}. "
      "Needed: the schema that the game's recorder and the inspector share. "
      "Next: git checkout -- src/moho/telemetry/PerformanceRecording.fbs")
  endif()
  set(_generated "${CMAKE_BINARY_DIR}/performance-recording")
  set(_header "${_generated}/PerformanceRecording_generated.h")
  get_property(_made GLOBAL PROPERTY SCFA_PERFORMANCE_RECORDING_SCHEMA_MADE SET)
  if(NOT _made)
    set_property(GLOBAL PROPERTY SCFA_PERFORMANCE_RECORDING_SCHEMA_MADE ON)
    if(NOT SCFA_DEPENDENCIES_DIR)
      set(SCFA_DEPENDENCIES_DIR "${_scfa_root}/dependencies")
    endif()
    scfa_library_folder(_folder _ours flatbuffers SCFA_FLATBUFFERS_DIR)
    if(NOT EXISTS "${_folder}/include/flatbuffers/flatbuffers.h")
      # A build that has not fetched the pinned library yet (the inspector's own build): fetch only it, as the
      # architecture guard's build does.
      set(SCFA_DEPENDENCIES_ONLY flatbuffers)
      include("${_scfa_root}/cmake/ScfaDependencies.cmake")
      scfa_library_folder(_folder _ours flatbuffers SCFA_FLATBUFFERS_DIR)
    endif()
    if(NOT EXISTS "${_folder}/include/flatbuffers/flatbuffers.h")
      message(FATAL_ERROR
        "Performance recording schema: no FlatBuffers headers in ${_folder}. "
        "Needed: the FlatBuffers pinned in cmake/settings/tools.cmake. "
        "Next: cmake -DSCFA_DEPENDENCIES_ONLY=flatbuffers -P cmake/ScfaDependencies.cmake")
    endif()
    set_property(GLOBAL PROPERTY SCFA_PERFORMANCE_RECORDING_FLATBUFFERS "${_folder}")
    scfa_glob_pattern(_pattern "${_folder}")
    file(GLOB _flatc_sources CONFIGURE_DEPENDS "${_pattern}/src/*.cpp" "${_pattern}/include/codegen/*.cc"
      "${_pattern}/grpc/src/compiler/*.cc")
    list(FILTER _flatc_sources EXCLUDE REGEX "/flathash\\.cpp$") # a program of its own
    if(SCFA_PLATFORM_ANDROID)
      # An Android build cannot run what it builds: the schema compiler is built for the build machine, with its
      # own compiler, from the same pinned sources (the pattern of cmake/ScfaLuaArchive.cmake's packer).
      include(ExternalProject)
      set(_host_src "${_generated}/host-src")
      set(_host_bin "${_generated}/host")
      file(MAKE_DIRECTORY "${_host_src}")
      file(GLOB_RECURSE _flatc_headers CONFIGURE_DEPENDS "${_pattern}/src/*.h" "${_pattern}/include/*.h"
        "${_pattern}/grpc/src/compiler/*.h")
      set(_mini [=[
cmake_minimum_required(VERSION 3.20)
project(scfa_performance_flatc_host LANGUAGES CXX)
set(_files "@_flatc_sources@;@_flatc_headers@")
add_executable(flatc ${_files})
target_compile_features(flatc PRIVATE cxx_std_17)
target_include_directories(flatc SYSTEM PRIVATE "@_folder@/include" "@_folder@/grpc")
set_target_properties(flatc PROPERTIES COMPILE_WARNING_AS_ERROR OFF)
]=])
      # Written only when it differs, as it does when a source or header comes or goes.
      file(CONFIGURE OUTPUT "${_host_src}/CMakeLists.txt" CONTENT "${_mini}" @ONLY)
      ExternalProject_Add(scfa_performance_flatc_host
        SOURCE_DIR "${_host_src}"
        BINARY_DIR "${_host_bin}"
        DOWNLOAD_COMMAND ""
        UPDATE_COMMAND ""
        CMAKE_ARGS -DCMAKE_BUILD_TYPE=Release "-DCMAKE_INSTALL_PREFIX=<INSTALL_DIR>"
        INSTALL_COMMAND ""
        BUILD_BYPRODUCTS "${_host_bin}/flatc${CMAKE_HOST_EXECUTABLE_SUFFIX}")
      set(_flatc "${_host_bin}/flatc${CMAKE_HOST_EXECUTABLE_SUFFIX}")
      # Built again when its sources or its project change, as the build machine's own build would be.
      ExternalProject_Add_StepDependencies(scfa_performance_flatc_host build
        "${_host_src}/CMakeLists.txt" ${_flatc_sources} ${_flatc_headers})
      set(_flatc_target scfa_performance_flatc_host)
    else()
      add_executable(scfa_performance_flatc EXCLUDE_FROM_ALL ${_flatc_sources})
      target_compile_features(scfa_performance_flatc PRIVATE cxx_std_17)
      target_include_directories(scfa_performance_flatc SYSTEM PRIVATE "${_folder}/include" "${_folder}/grpc")
      set_target_properties(scfa_performance_flatc PROPERTIES COMPILE_WARNING_AS_ERROR OFF)
      # It stands in the game's build, so it takes the rows that every library there takes (FOR engine,
      # cmake/ScfaCheckSettings.cmake) and its own row (flatc-exceptions). A build that has not read the settings
      # (tools/performance alone) takes its compiler's defaults.
      if(COMMAND scfa_options_for)
        scfa_options_for(_flatc_options compile engine flatc)
        target_compile_options(scfa_performance_flatc PRIVATE ${_flatc_options})
      endif()
      set(_flatc "$<TARGET_FILE:scfa_performance_flatc>")
      set(_flatc_target scfa_performance_flatc)
    endif()
    file(MAKE_DIRECTORY "${_generated}")
    # The flags the schema file itself states (its head comment), no others.
    add_custom_command(OUTPUT "${_header}"
      COMMAND "${_flatc}" --cpp --cpp-std c++17 --scoped-enums --gen-object-api --warnings-as-errors
        -o "${_generated}" "${_schema}"
      # The compiler's file too: an ExternalProject is a target with no file of its own to depend on.
      DEPENDS "${_schema}" ${_flatc_target} "${_flatc}"
      COMMENT "Making the C++ of PerformanceRecording.fbs" VERBATIM)
    # A rule that makes a file is known only to the targets of the folder that states it, and the engine (src) and its
    # tests (tests) each call this function: the target below is known in every folder, so each of them waits for it.
    add_custom_target(scfa_performance_recording_header DEPENDS "${_header}")
  endif()
  get_property(_folder GLOBAL PROPERTY SCFA_PERFORMANCE_RECORDING_FLATBUFFERS)
  target_sources(${target} PRIVATE "${_header}")
  add_dependencies(${target} scfa_performance_recording_header)
  set(${out} "${_folder}/include" "${_generated}" PARENT_SCOPE)
endfunction()
