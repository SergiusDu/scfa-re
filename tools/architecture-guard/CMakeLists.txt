# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# architecture-guard: the program that holds a module to its own declaration of parts and directions. A project of its
# own, without any part of the game.
#
# The parts come from architecture.module, the same file that the program judges itself by, so the build cannot know
# other parts than the check. Each part is compiled alone, and `links_<part>` links each as a library with the parts
# that it may use and no others: a call that was declared by hand, past the layers, finds nothing there.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks

include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION})
project(architecture_guard LANGUAGES CXX)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/target.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/adapters/outbound/store/libraries/part-libraries.cmake")

# The settings of this project alone, and a build type for a build that asks for none.
function(scfa_architecture_guard_setup)
  if(PROJECT_IS_TOP_LEVEL AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type when the guard is built alone")
  endif()
  set(CMAKE_COMPILE_WARNING_AS_ERROR ON PARENT_SCOPE)
  # The parts are linked as shared libraries too, and those of Windows offer only what they are told to.
  set(CMAKE_POSITION_INDEPENDENT_CODE ON PARENT_SCOPE)
  set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON PARENT_SCOPE)
endfunction()
scfa_architecture_guard_setup()

# scfa_architecture_guard_parts(<file>)
#
# Sets PARTS to the parts that the declaration <file> has, in its order, and USES_<part> to those that each may use.
function(scfa_architecture_guard_parts file)
  # These signs would split a line of a CMake list, or join two. No part is called with one of them.
  file(READ "${file}" lines)
  string(REGEX REPLACE "[][;\\\\]" "_" lines "${lines}")
  string(REGEX REPLACE "[\r\n]+" ";" lines "${lines}")
  set(parts "")
  set(layer_uses "")
  set(inside_part FALSE)
  foreach(line IN LISTS lines)
    string(REGEX REPLACE "#.*" "" line "${line}")
    string(REGEX REPLACE "[ \t]+" ";" words "${line}")
    list(REMOVE_ITEM words "")
    if(NOT words)
      continue()
    endif()
    list(POP_FRONT words word)
    if(word STREQUAL "layer")
      set(layer_uses "")
      set(inside_part FALSE)
    elseif(word STREQUAL "part")
      list(APPEND parts "${words}")
      set(part "${words}")
      set(uses_${part} "${layer_uses}")
      set(inside_part TRUE)
    elseif(word STREQUAL "use" AND inside_part)
      list(APPEND uses_${part} ${words})
    elseif(word STREQUAL "use")
      list(APPEND layer_uses ${words})
    endif()
  endforeach()
  foreach(part IN LISTS parts)
    set(USES_${part} "${uses_${part}}" PARENT_SCOPE)
  endforeach()
  set(PARTS "${parts}" PARENT_SCOPE)
endfunction()

# What every part is compiled with, and nothing that a part could reach another one by.
function(scfa_architecture_guard_language)
  scfa_target(architecture_guard_language KIND INTERFACE
    FOR "the settings that every part of the guard is compiled with, and nothing more")
  target_compile_features(architecture_guard_language INTERFACE cxx_std_23)
  target_include_directories(architecture_guard_language INTERFACE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
  if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
    target_compile_options(architecture_guard_language INTERFACE /EHsc)
    target_compile_definitions(architecture_guard_language INTERFACE _CRT_SECURE_NO_WARNINGS)
  endif()
endfunction()

# scfa_architecture_guard_code(<folder> [BELOW])
#
# Sets SOURCES and HEADERS to the files of <folder>, with BELOW also of the folders below it, that end as the two lists of
# the reader of C++ say. What it reads is compiled, whatever its ending: else a file could be judged here and be in no
# build.
function(scfa_architecture_guard_code folder)
  cmake_parse_arguments(PARSE_ARGV 1 of "BELOW" "" "")
  set(glob GLOB)
  if(of_BELOW)
    set(glob GLOB_RECURSE)
  endif()
  set(reader "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/adapters/outbound/readers/cpp/CppReader.cpp")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${reader}")
  file(READ "${reader}" text)
  file(${glob} files CONFIGURE_DEPENDS "${folder}/*")
  foreach(kind Sources Headers)
    if(NOT text MATCHES "> k${kind}{([^}]+)}")
      scfa_fault(files-judged FOUND "${reader} has no list k${kind}"
        NEEDED "the list of endings of the reader of C++"
        NEXT "Name the endings in k${kind} in the reader, as the build takes its files from it")
    endif()
    string(REGEX MATCHALL "[a-z]+" endings "${CMAKE_MATCH_1}")
    list(JOIN endings "|" endings)
    set(found "${files}")
    list(FILTER found INCLUDE REGEX "\\.(${endings})$")
    string(TOUPPER "${kind}" kind)
    set(${kind} "${found}" PARENT_SCOPE)
  endforeach()
endfunction()

# Builds each part of the declaration alone, links each with the parts it may use, and makes the program from their
# objects. The names of the links are kept for whoever builds the tests of the guard in the same configure.
function(scfa_architecture_guard_build)
  set(declaration "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/architecture.module")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${declaration}")
  scfa_architecture_guard_parts("${declaration}")
  scfa_architecture_guard_language()
  set(objects "")
  set(link_targets "")
  foreach(part IN LISTS PARTS)
    string(MAKE_C_IDENTIFIER "${part}" name)
    scfa_architecture_guard_code("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/${part}")
    set(sources "${SOURCES}")
    # The start of the program stays out of the objects, for the tests bring a start of their own.
    set(start "${sources}")
    list(FILTER start INCLUDE REGEX "/Main\\.cpp$")
    list(FILTER sources EXCLUDE REGEX "/Main\\.cpp$")
    if(WIN32)
      list(FILTER sources EXCLUDE REGEX "Posix\\.cpp$")
    else()
      list(FILTER sources EXCLUDE REGEX "Windows\\.cpp$")
    endif()
    # Each header is compiled alone, so that none lives on what another one includes before it. The function is there for
    # a part of headers alone, and for Windows, where a library that offers nothing cannot be linked with.
    set(own "${CMAKE_CURRENT_BINARY_DIR}/parts/${name}.cpp")
    scfa_write("${own}" CONTENT "void ${name}_is_here() {}\n"
      WHY "each part gets a function of its own, so that a part of headers alone links on Windows too")
    foreach(header IN LISTS HEADERS)
      cmake_path(RELATIVE_PATH header BASE_DIRECTORY "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
      set(alone "${CMAKE_CURRENT_BINARY_DIR}/parts/${header}.cpp")
      scfa_write("${alone}" CONTENT "#include \"${header}\"\n"
        WHY "each header is compiled alone, so that none lives on what another one includes before it")
      list(APPEND own "${alone}")
    endforeach()
    # CMake knows some endings as another language, and passes over a file of a language that the project does not name.
    set_source_files_properties(${sources} PROPERTIES LANGUAGE CXX)

    scfa_target(part_${name} KIND OBJECT FOR "the objects of the part ${part}, compiled alone"
      SOURCES ${sources} ${own})
    target_link_libraries(part_${name} PRIVATE architecture_guard_language)
    # A part that needs a library of others brings it in a file of its own, and no other part gets to see it. Of the
    # parts of this program only the store of kept facts does.
    if(part STREQUAL "adapters/outbound/store")
      scfa_architecture_guard_kept_facts(part_${name}
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/adapters/outbound/store/schema/KeptFacts.fbs")
    endif()
    list(APPEND objects $<TARGET_OBJECTS:part_${name}>)

    if(start)
      scfa_target(links_${name} KIND EXECUTABLE EXCLUDE_FROM_ALL
        FOR "links the start of the part ${part} with the parts it may use and no others"
        SOURCES "${start}" $<TARGET_OBJECTS:part_${name}>)
      target_link_libraries(links_${name} PRIVATE architecture_guard_language)
      set(start_of_program "${start}")
    else()
      scfa_target(links_${name} KIND SHARED EXCLUDE_FROM_ALL
        FOR "links the part ${part} with the parts it may use and no others"
        SOURCES $<TARGET_OBJECTS:part_${name}>)
    endif()
    set_target_properties(links_${name} PROPERTIES LINKER_LANGUAGE CXX)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
      target_link_options(links_${name} PRIVATE LINKER:-z,defs) # the other systems refuse a missing function anyway
    endif()
    foreach(used IN LISTS USES_${part})
      string(MAKE_C_IDENTIFIER "${used}" used)
      target_link_libraries(links_${name} PRIVATE links_${used})
    endforeach()
    list(APPEND link_targets links_${name})
    set_property(GLOBAL APPEND PROPERTY SCFA_ARCHITECTURE_GUARD_LINKS links_${name})
  endforeach()

  # The objects of all parts, without the start of the program.
  scfa_target(architecture_guard_parts_of_program KIND INTERFACE
    FOR "the objects of all parts of the guard, without the start of its program")
  target_sources(architecture_guard_parts_of_program INTERFACE ${objects})
  target_link_libraries(architecture_guard_parts_of_program INTERFACE architecture_guard_language)

  # There is no program without the proof that its layers hold: building it builds each links library too.
  scfa_target(architecture-guard KIND EXECUTABLE
    FOR "holds each module that declares its architecture to that declaration"
    SOURCES "${start_of_program}")
  target_link_libraries(architecture-guard PRIVATE architecture_guard_parts_of_program)
  add_dependencies(architecture-guard ${link_targets})
endfunction()
scfa_architecture_guard_build()
