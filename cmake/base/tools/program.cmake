include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# A program for this computer that only makes or reads files for others: C++23, and what its compiler warns of stops it.
# An option of the compiler has its row in cmake/settings, so none stands here.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
#
#   scfa_tool_program(<name> [THREADS] FOR "<what it is for>" SOURCES <file>... [INCLUDES <folder>...]
#               [LIBRARY_INCLUDES <folder of a library's headers, whose warnings are not ours>...])
include("${CMAKE_CURRENT_LIST_DIR}/../marks/target.cmake")

function(scfa_tool_program name)
  cmake_parse_arguments(PARSE_ARGV 1 it "THREADS" "FOR" "SOURCES;INCLUDES;LIBRARY_INCLUDES")
  scfa_target(${name} KIND EXECUTABLE FOR "${it_FOR}" SOURCES ${it_SOURCES})
  set_target_properties(${name} PROPERTIES CXX_STANDARD 23 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF
    COMPILE_WARNING_AS_ERROR ON)
  if(DEFINED it_INCLUDES)
    target_include_directories(${name} PRIVATE ${it_INCLUDES})
  endif()
  if(DEFINED it_LIBRARY_INCLUDES)
    target_include_directories(${name} SYSTEM PRIVATE ${it_LIBRARY_INCLUDES})
  endif()
  if(it_THREADS)
    find_package(Threads REQUIRED)
    target_link_libraries(${name} PRIVATE Threads::Threads)
  endif()
endfunction()
