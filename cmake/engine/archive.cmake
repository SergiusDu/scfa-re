include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1066
#
# Puts the engine's objects into one archive for the tests. A test that names them one by one makes CMake write some
# thousand paths for each program.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/SIMULATION_AND_RELEASE.md#tests-and-the-engine
#
#   scfa_engine_archive(<name> OF <object library>... FOR "<which tests take it>")
#
# The libraries stand in the order of the program that is shipped. A test links <name>, and gets every object of the archive,
# also one that nothing names: they register themselves when the program starts. The test's own files start before them, as
# CMake puts a program's objects before its libraries; in the shipped programs they come last. Two of the engine's files that
# tests add for themselves register a console variable then, and the console makes its list for whoever comes first. One that
# asks for a type of the engine throws, so its test fails at once.
# Guard: https://github.com/Draiget/scfa-re/blob/master/tests/launch/engine-archive.cmake
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/target.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/test.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../options/named-options.cmake")

# Stops when the linker cannot take each object of an archive.
function(scfa_look_at_linker)
  if(NOT CMAKE_CXX_LINK_LIBRARY_USING_WHOLE_ARCHIVE_SUPPORTED AND NOT CMAKE_LINK_LIBRARY_USING_WHOLE_ARCHIVE_SUPPORTED)
    scfa_fault(engine-whole FOUND "the linker ${CMAKE_CXX_COMPILER_LINKER} takes no archive whole" NEEDED "a linker that does"
      NEXT "Take the linker of cmake/settings/tools.cmake")
  endif()
endfunction()

function(scfa_engine_archive name)
  cmake_parse_arguments(PARSE_ARGV 1 it "" "FOR" "OF")
  scfa_look_at_linker()
  set(wanted ${it_OF})
  list(TRANSFORM wanted REPLACE "^(.+)$" "$<TARGET_OBJECTS:\\1>")
  list(JOIN wanted "$<SEMICOLON>" wanted)
  if(TARGET scfa_build_info_of_tests) # in the place of the engine's own, which each commit makes anew: ../engine/build-info.cmake
    set(own "^.*/scfa/core/diagnostics/BuildInfo[.]cpp[.]o(bj)?$")
    set(wanted "$<LIST:TRANSFORM,${wanted},REPLACE,${own},$<TARGET_OBJECTS:scfa_build_info_of_tests>>")
  endif()
  set(members "${wanted}")
  scfa_test_engine_objects(${it_OF}) # who links it needs the whole engine: the label Engine
  scfa_target(${name}_archive KIND STATIC FOR "${it_FOR}" SOURCES "${members}" EXCLUDE_FROM_ALL)
  set_target_properties(${name}_archive PROPERTIES LINKER_LANGUAGE CXX)
  # GUARDED(speed): on Windows the archive is thin, it names the objects and holds no copy of them.
  #   Why: a full one is a file of 426 MB that each link reads again: the links of all tests take 5 % longer.
  #   Evidence: https://github.com/Draiget/scfa-re/blob/master/docs/development/build/SIMULATION_AND_RELEASE.md#tests-and-the-engine
  #   Guard: the rule engine-thin in cmake/engine/archive-order.cmake, which each build with this archive runs
  #   To change it: measure the links of all tests again, on several machines
  scfa_named_options(thin_words archive thin-archive) # which systems, and why not the others: cmake/settings/named.cmake
  set(thin OFF)
  if(thin_words)
    set(thin ON)
    set_target_properties(${name}_archive PROPERTIES STATIC_LIBRARY_OPTIONS "${thin_words}")
  endif()
  set(objects "${CMAKE_CURRENT_BINARY_DIR}/${name}-objects-$<CONFIG>.txt")
  file(GENERATE OUTPUT "${objects}" CONTENT "$<JOIN:${wanted},\n>\n")
  # The archive holds the objects as its command names them. So the order can change with the list, the archiver and this file
  # alone, and not with a changed object: the look waits for the archive, but is not made again after each edit.
  scfa_step(${name}_order DOES "Comparing the order of the objects in ${name} with the engine's"
    BECAUSE "another order makes the engine's static objects in another order than in the game"
    IN "${objects}" "${CMAKE_AR}" "${CMAKE_CURRENT_FUNCTION_LIST_FILE}" "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/archive-order.cmake"
    OUT "${CMAKE_CURRENT_BINARY_DIR}/${name}-order.stamp"
    COMMAND "${CMAKE_COMMAND}" "-DAR=${CMAKE_AR}" "-DARCHIVE=$<TARGET_FILE:${name}_archive>" "-DOBJECTS=${objects}" -DTHIN=${thin}
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/archive-order.cmake"
    COMMAND "${CMAKE_COMMAND}" -E touch "${CMAKE_CURRENT_BINARY_DIR}/${name}-order.stamp")
  add_dependencies(${name}_order ${name}_archive)
  scfa_target(${name} KIND INTERFACE FOR "${it_FOR}")
  # The link of a test waits for the look, and not the compiling of its sources: add_dependencies would keep each of them
  # back until the whole engine is compiled.
  set_target_properties(${name} PROPERTIES INTERFACE_LINK_DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/${name}-order.stamp")
  # What the engine asks of its users comes from the object library; its objects come with it only for a target that links it
  # itself. https://cmake.org/cmake/help/latest/command/target_link_libraries.html#linking-object-libraries
  target_link_libraries(${name} INTERFACE "$<LINK_LIBRARY:WHOLE_ARCHIVE,${name}_archive>" ${it_OF})
endfunction()

# The DirectX runtime is optional for Windows tests, including the coverage form that keeps uncalled functions.
function(scfa_delay_test_directx target)
  scfa_target_takes(${target} INTERFACE link d3dx-late)
  target_link_libraries(${target} INTERFACE delayimp)
endfunction()
