include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# A program that the build itself starts. A build for another system, a phone or Windows, cannot run what it makes, so there
# it is made for the computer that builds, once for each change of what it is made from.
# Not CMAKE_CROSSCOMPILING: every toolchain file sets that, also for the system that it runs on.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
#
#   scfa_builds_for_another_system(<out>)
#   scfa_program_for_this_computer(<target> <out> FOR "<what it is for>" SOURCES <file>... [READS <header>...]
#     [INCLUDES <folder>...] [LIBRARY_INCLUDES <folder of a library's headers>...])
#     Sets <out> to the path of the program. The target has no file of its own: what starts it names both in DEPENDS.
include("${CMAKE_CURRENT_LIST_DIR}/../toolchains/toolchain-of-this-computer.cmake")
include(ExternalProject)

function(scfa_builds_for_another_system out)
  set(another OFF)
  if(NOT CMAKE_HOST_SYSTEM_NAME STREQUAL CMAKE_SYSTEM_NAME)
    set(another ON)
  endif()
  set(${out} ${another} PARENT_SCOPE)
endfunction()

function(scfa_program_for_this_computer target out)
  cmake_parse_arguments(PARSE_ARGV 2 it "" "FOR" "SOURCES;READS;INCLUDES;LIBRARY_INCLUDES")
  foreach(words IN ITEMS READS INCLUDES LIBRARY_INCLUDES)
    if(NOT DEFINED it_${words})
      set(it_${words} "")
    endif()
  endforeach()
  # The pinned compiler, where the build has one that runs here: that of a phone's build makes programs of Android alone.
  set(compiler "")
  if(SCFA_PLATFORM_WINDOWS)
    scfa_own_toolchain(own "${PROJECT_SOURCE_DIR}")
    set(compiler "-DCMAKE_TOOLCHAIN_FILE:FILEPATH=${own}" "-DSCFA_MACOS_LLVM_ROOT:PATH=${SCFA_LLVM_ROOT}"
      "-DSCFA_LINUX_LLVM_ROOT:PATH=${SCFA_LLVM_ROOT}")
  endif()
  set(folder "${PROJECT_BINARY_DIR}/host/${target}")
  set(program "${folder}/${target}${CMAKE_HOST_EXECUTABLE_SUFFIX}")
  set(project "${PROJECT_SOURCE_DIR}/tools/made-for-this-computer")
  ExternalProject_Add(${target}
    SOURCE_DIR "${project}"
    BINARY_DIR "${folder}"
    DOWNLOAD_COMMAND ""
    UPDATE_COMMAND ""
    # Nothing is installed. The prefix is named because from CMake 4.5 on it has to be (its policy CMP0225).
    CMAKE_ARGS -DCMAKE_BUILD_TYPE=Release "-DCMAKE_INSTALL_PREFIX=<INSTALL_DIR>"
    CMAKE_CACHE_ARGS ${compiler} "-DSCFA_PROGRAM:STRING=${target}" "-DSCFA_PROGRAM_FOR:STRING=${it_FOR}"
      "-DSCFA_PROGRAM_SOURCES:STRING=${it_SOURCES}" "-DSCFA_PROGRAM_INCLUDES:STRING=${it_INCLUDES}"
      "-DSCFA_PROGRAM_LIBRARY_INCLUDES:STRING=${it_LIBRARY_INCLUDES}"
    INSTALL_COMMAND ""
    BUILD_BYPRODUCTS "${program}")
  ExternalProject_Add_StepDependencies(${target} build ${it_SOURCES} ${it_READS} "${project}/CMakeLists.txt")
  set(${out} "${program}" PARENT_SCOPE)
endfunction()
