# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/908
#
# Builds scfa_replays (tools/replays/README.md) for who starts it by hand, and for the jobs at GitHub, from any folder:
#
#   cmake -P cmake/launch/build-replays-program.cmake
#   build/replays-tool/scfa_replays --help
#
# It does nothing when no source of the program changed. It needs CMake, Ninja and a C++ compiler. `scfa test <how>
# replays` and `scfa profile` do this by themselves. With -DTOOLS=ON before -P it first fetches those that this computer
# lacks or has too old, as the commands of scfa do. -DBUILD=<folder> puts it elsewhere than into build/replays-tool.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../deps/host-check-program.cmake")

if(TOOLS)
  include("${CMAKE_CURRENT_LIST_DIR}/../cache/bring-tools.cmake")
  set(tools "ALL cmake" "ALL ninja")
  if(CMAKE_HOST_WIN32) # the others have a compiler of their own
    list(APPEND tools "WINDOWS llvm")
  endif()
  scfa_bring_tools(folders wrong OFF ${tools})
  if(wrong)
    scfa_fault(tool-missing FOUND "${wrong}" NEEDED "the tools of cmake/settings/tools.cmake"
      NEXT "With a network, start it once more")
  endif()
  scfa_tools_first(${folders})
  foreach(folder IN LISTS folders)
    if(folder MATCHES "/tool-llvm-")
      cmake_path(GET folder PARENT_PATH root)
      set(ENV{LLVM_ROOT} "${root}")
    endif()
  endforeach()
  scfa_run(WHY "the CMake that came builds the program"
    COMMAND cmake "-DBUILD=${BUILD}" -P "${CMAKE_CURRENT_LIST_DIR}/build-replays-program.cmake")
  return()
endif()

if(NOT BUILD)
  cmake_path(SET BUILD NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../../build/replays-tool")
endif()
scfa_small_tool(program scfa_replays tools/replays "${BUILD}")
message(STATUS "${program}")
