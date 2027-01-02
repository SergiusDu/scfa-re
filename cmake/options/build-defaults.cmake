include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Gives the initial language settings and compile definitions shared by the platforms.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/every-target.cmake")

function(scfa_initial_definitions)
  # Flow-field pathing is built in by default and enabled at run time by path_FlowField.
  option(SCFA_FLOWFIELD_PATHING "Build the experimental flow-field pathing" ON)
  if(SCFA_FLOWFIELD_PATHING)
    scfa_every_target(COMPILE_DEFINITIONS SCFA_FLOWFIELD_PATHING=1)
  endif()
endfunction()

function(scfa_project_languages)
  # Only Windows uses the resource compiler. The toolchain is read inside project().
  set(_scfa_posix OFF)
  set(_scfa_languages C CXX RC)
  if(DEFINED CMAKE_TOOLCHAIN_FILE)
    string(REPLACE "\\" "/" _scfa_toolchain "${CMAKE_TOOLCHAIN_FILE}")
    if(_scfa_toolchain MATCHES "(^|/)((linux|macos)-clang|android)-[^/]*\\.cmake$")
      set(_scfa_posix ON)
      list(REMOVE_ITEM _scfa_languages RC)
    endif()
  endif()
  return(PROPAGATE _scfa_posix _scfa_languages)
endfunction()

function(scfa_language_defaults)
  set(CMAKE_CXX_STANDARD 23)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
  set(CMAKE_C_STANDARD 17)
  set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
  return(PROPAGATE CMAKE_CXX_STANDARD CMAKE_CXX_STANDARD_REQUIRED CMAKE_CXX_EXTENSIONS CMAKE_C_STANDARD
    CMAKE_EXPORT_COMPILE_COMMANDS)
endfunction()
