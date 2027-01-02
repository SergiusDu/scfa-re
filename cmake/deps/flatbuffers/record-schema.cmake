include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The format in which our own programs hand records to each other: the pinned FlatBuffers, and the C++ of a record, made
# from its schema. The schema compiler, flatc, runs while the project is built, so it is made for the computer that builds.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#adding-something
#
#   scfa_add_flatbuffers()
#     Once for a build, whoever comes later finds them: the headers as scfa_flatbuffers, the schema compiler, and
#     scfa_flatbuffers_parser, the library's reader of JSON.
#   scfa_record_schema_header(<step> <out> SCHEMA <file.fbs> FOLDER <folder> BECAUSE "<why both sides need one layout>")
#     Sets <out> to <folder>/<file>_generated.h, which the step makes. Needs scfa_add_flatbuffers.
#
# SCFA_FLATBUFFERS_DIR names a folder of somebody's own with the library, SCFA_FLATC a schema compiler that is there.
include("${CMAKE_CURRENT_LIST_DIR}/../library-folder.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/glob.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/target.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/tools/made-for-this-computer.cmake")

# Sets <out> to the folder of the library, fetched when it is ours and not there.
function(_scfa_flatbuffers_folder out)
  if(NOT SCFA_DEPENDENCIES_DIR) # a project that builds one tool alone
    cmake_path(SET SCFA_DEPENDENCIES_DIR NORMALIZE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../dependencies")
  endif()
  scfa_library_folder(folder pinned flatbuffers SCFA_FLATBUFFERS_DIR)
  if(pinned AND (NOT DEFINED SCFA_FETCH_DEPENDENCIES OR SCFA_FETCH_DEPENDENCIES))
    set(SCFA_DEPENDENCIES_ONLY flatbuffers)
    include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../dependencies.cmake")
  endif()
  if(NOT EXISTS "${folder}/include/flatbuffers/flatbuffers.h")
    scfa_fault(program-end FOUND "no FlatBuffers headers in ${folder}"
      NEEDED "the FlatBuffers of cmake/settings/tools.cmake"
      NEXT "Run cmake -DSCFA_DEPENDENCIES_ONLY=flatbuffers -P cmake/deps/dependencies.cmake")
  endif()
  set(${out} "${folder}" PARENT_SCOPE)
endfunction()

function(_scfa_compile_as_flatbuffers target)
  target_compile_features(${target} PRIVATE cxx_std_17)
  set_target_properties(${target} PROPERTIES FOLDER "dependencies")
  if(COMMAND scfa_compile_for) # not in a project that builds one tool alone
    scfa_compile_for(engine ${target})
  endif()
endfunction()

# Sets <flatc> to the path of the schema compiler, and <needs> to what a step that starts it has in its inputs.
function(_scfa_add_flatc library flatc needs)
  if(SCFA_FLATC)
    find_program(SCFA_FLATC flatc REQUIRED)
    set(${flatc} "${SCFA_FLATC}" PARENT_SCOPE)
    set(${needs} "${SCFA_FLATC}" PARENT_SCOPE)
    return()
  endif()
  set(purpose "makes the C++ of a record from its schema")
  scfa_glob_pattern(pattern "${library}")
  file(GLOB sources CONFIGURE_DEPENDS "${pattern}/src/*.cpp" "${pattern}/include/codegen/*.cc"
    "${pattern}/grpc/src/compiler/*.cc")
  list(REMOVE_ITEM sources "${library}/src/flathash.cpp") # a program of its own
  set(folders "${library}/include" "${library}/grpc")
  scfa_builds_for_another_system(another)
  if(another)
    file(GLOB_RECURSE headers CONFIGURE_DEPENDS "${pattern}/include/*.h" "${pattern}/src/*.h"
      "${pattern}/grpc/*.h")
    scfa_program_for_this_computer(scfa_flatc program FOR "${purpose}"
      SOURCES ${sources} READS ${headers} LIBRARY_INCLUDES ${folders})
    set(${flatc} "${program}" PARENT_SCOPE)
    set(${needs} scfa_flatc "${program}" PARENT_SCOPE)
    return()
  endif()
  get_target_property(parser scfa_flatbuffers_parser SOURCES)
  list(REMOVE_ITEM sources ${parser}) # compiled once
  scfa_target(scfa_flatc KIND EXECUTABLE FOR "${purpose}" SOURCES ${sources} EXCLUDE_FROM_ALL)
  target_include_directories(scfa_flatc SYSTEM PRIVATE ${folders})
  target_link_libraries(scfa_flatc PRIVATE scfa_flatbuffers_parser)
  _scfa_compile_as_flatbuffers(scfa_flatc)
  set(${flatc} "$<TARGET_FILE:scfa_flatc>" PARENT_SCOPE)
  set(${needs} scfa_flatc PARENT_SCOPE)
endfunction()

function(scfa_add_flatbuffers)
  if(TARGET scfa_flatbuffers)
    return()
  endif()
  _scfa_flatbuffers_folder(library)
  scfa_target(scfa_flatbuffers_parser KIND STATIC EXCLUDE_FROM_ALL
    FOR "reads schemas and JSON: for the schema compiler, and for a program that reads the JSON of others"
    SOURCES "${library}/src/idl_parser.cpp" "${library}/src/util.cpp")
  target_include_directories(scfa_flatbuffers_parser SYSTEM PUBLIC "${library}/include")
  _scfa_compile_as_flatbuffers(scfa_flatbuffers_parser)
  _scfa_add_flatc("${library}" flatc needs)
  scfa_target(scfa_flatbuffers KIND INTERFACE FOR "the headers by which a program writes, verifies and reads a record")
  target_include_directories(scfa_flatbuffers SYSTEM INTERFACE "${library}/include")
  set_target_properties(scfa_flatbuffers PROPERTIES
    SCFA_HEADERS "${library}/include" SCFA_FLATC "${flatc}" SCFA_FLATC_NEEDS "${needs}")
endfunction()

function(scfa_record_schema_header step out)
  cmake_parse_arguments(PARSE_ARGV 2 it "" "SCHEMA;FOLDER;BECAUSE" "")
  get_target_property(flatc scfa_flatbuffers SCFA_FLATC)
  get_target_property(needs scfa_flatbuffers SCFA_FLATC_NEEDS)
  cmake_path(GET it_SCHEMA STEM name)
  set(header "${it_FOLDER}/${name}_generated.h")
  scfa_step(${step} DOES "Making the C++ of the record ${name}" BECAUSE "${it_BECAUSE}"
    IN "${it_SCHEMA}" ${needs} OUT "${header}"
    COMMAND "${flatc}" --cpp --cpp-std c++17 --scoped-enums --warnings-as-errors -o "${it_FOLDER}" "${it_SCHEMA}")
  set(${out} "${header}" PARENT_SCOPE)
endfunction()
