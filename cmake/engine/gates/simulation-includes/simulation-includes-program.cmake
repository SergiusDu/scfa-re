include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The program that reads the commands and the log, made for the computer that builds.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
include("${CMAKE_CURRENT_LIST_DIR}/../../../base/marks/target.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../base/tools/made-for-this-computer.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../deps/flatbuffers/record-schema.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../../tools/architecture-guard/adapters/simulation-includes/program-sources.cmake")

# Sets <headers> to the C++ of the program's records, which the steps <steps> make in <into>.
function(_scfa_simulation_includes_records headers steps folder into)
  scfa_add_flatbuffers()
  scfa_simulation_includes_schemas(schemas)
  set(made "")
  set(by "")
  foreach(schema IN LISTS schemas)
    cmake_path(GET schema STEM name)
    string(REPLACE "-" "_" step "scfa_${name}_schema")
    scfa_record_schema_header(${step} header SCHEMA "${folder}/${schema}" FOLDER "${into}"
      BECAUSE "the one that writes the record and the one that reads it need the same layout")
    list(APPEND made "${header}")
    list(APPEND by ${step})
  endforeach()
  set(${headers} "${made}" PARENT_SCOPE)
  set(${steps} "${by}" PARENT_SCOPE)
endfunction()

# Sets SCFA_SIMULATION_INCLUDES_PROGRAM to its path, and SCFA_SIMULATION_INCLUDES_NEEDS to what a step that starts it has
# in its inputs.
function(scfa_add_simulation_includes_program)
  set(checker "${PROJECT_SOURCE_DIR}/tools/architecture-guard")
  set(folder "${checker}/adapters/simulation-includes")
  scfa_simulation_includes_files(sources headers)
  list(TRANSFORM sources PREPEND "${folder}/")
  list(TRANSFORM headers PREPEND "${folder}/")
  set(into "${PROJECT_BINARY_DIR}/gates/simulation-includes/program")
  _scfa_simulation_includes_records(records steps "${folder}" "${into}/records")
  set(purpose "checks which files the simulation was compiled with")
  scfa_builds_for_another_system(another)
  if(another)
    get_target_property(library scfa_flatbuffers SCFA_HEADERS)
    get_target_property(parser scfa_flatbuffers_parser SOURCES)
    scfa_program_for_this_computer(scfa_simulation_includes program FOR "${purpose}"
      SOURCES ${sources} ${parser} READS ${headers} ${records}
      LIBRARY_INCLUDES "${into}/records" "${library}")
  else()
    scfa_target(scfa_simulation_includes KIND EXECUTABLE EXCLUDE_FROM_ALL FOR "${purpose}"
      SOURCES ${sources} ${records})
    target_compile_features(scfa_simulation_includes PRIVATE cxx_std_23)
    scfa_target_takes(scfa_simulation_includes PRIVATE link wide-start) # on Windows it begins at wmain
    target_include_directories(scfa_simulation_includes SYSTEM PRIVATE "${into}/records")
    target_link_libraries(scfa_simulation_includes PRIVATE scfa_codegen scfa_flatbuffers scfa_flatbuffers_parser)
    scfa_ours(scfa_simulation_includes)
    set_target_properties(scfa_simulation_includes PROPERTIES FOLDER "Tools")
    set(program "$<TARGET_FILE:scfa_simulation_includes>")
  endif()
  add_dependencies(scfa_simulation_includes ${steps})
  set(SCFA_SIMULATION_INCLUDES_PROGRAM "${program}")
  set(SCFA_SIMULATION_INCLUDES_NEEDS scfa_simulation_includes "${program}")
  return(PROPAGATE SCFA_SIMULATION_INCLUDES_PROGRAM SCFA_SIMULATION_INCLUDES_NEEDS)
endfunction()
