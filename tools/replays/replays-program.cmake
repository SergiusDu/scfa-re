include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/908
#
# scfa_replays (Main.cpp), the program that plays recorded games, and the list of its sources, which its tests are built
# from too (tests/launch/replay-player-in-launch-tests.cmake).
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/platform.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/tools/program.cmake")

# Sets <out> to its sources but Main.cpp, with those of the engine that start a program and read a recording.
function(scfa_sources_of_replays_program out)
  set(own "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
  set(sources Api.cpp Charts.cpp Corpus.cpp Course.cpp Export.cpp Faf.cpp Files.cpp Home.cpp HomeCommands.cpp HomeGame.cpp
    HomePool.cpp HomeRunner.cpp HomeScreen.cpp ManifestCommand.cpp Measure.cpp Options.cpp Pack.cpp PerfReport.cpp
    Plan.cpp Prepare.cpp Prewarm.cpp Probe.cpp Recording.cpp Report.cpp ServerGame.cpp Shard.cpp ShardCommand.cpp
    Stage.cpp Stretch.cpp SyncCommand.cpp SyncRules.cpp SyncTable.cpp SyncWriters.cpp Text.cpp UnpackCommand.cpp
    Views.cpp Zip.cpp)
  if(SCFA_PLATFORM_WINDOWS)
    list(APPEND sources HomeSystemWindows.cpp ../../src/platform/windows/ProcessWindows.cpp)
  else()
    list(APPEND sources HomeSystemPosix.cpp ../../src/platform/posix/ProcessPosix.cpp)
  endif()
  list(APPEND sources ../../src/online/FafReplay.cpp ../../src/headless/SimProbeReplay.cpp
    ../../src/remote/SyncPolicy.cpp)
  list(TRANSFORM sources PREPEND "${own}/")
  set(${out} "${sources}" PARENT_SCOPE)
endfunction()

# Adds scfa_replays. The caller has added scfa_zlib and scfa_zstd, which unpack recordings.
function(scfa_add_replays_program)
  include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../cmake/options/named-options.cmake")
  set(own "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
  scfa_sources_of_replays_program(sources)
  scfa_tool_program(scfa_replays FOR "plays recorded games and says which one no longer comes out as it was"
    INCLUDES "${own}/../../src"
    SOURCES "${own}/Main.cpp" ${sources} "${own}/../../src/online/Json.cpp"
      "${own}/../../src/scfa/core/algorithms/SHA256.cpp")
  scfa_named_options(warnings compile warnings)
  target_compile_options(scfa_replays PRIVATE ${warnings})
  target_link_libraries(scfa_replays PRIVATE scfa_zlib scfa_zstd)
  if(SCFA_PLATFORM_WINDOWS)
    target_link_libraries(scfa_replays PRIVATE ole32 shell32)
  endif()
endfunction()

# Fetches the two libraries that unpack recordings, and gives scfa_codegen, whose options they ask for, no options: this
# program computes nothing of the simulation.
function(scfa_prepare_replays_libraries)
  cmake_path(SET SCFA_DEPENDENCIES_DIR NORMALIZE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../dependencies")
  set(SCFA_DEPENDENCIES_ONLY zlib zstd)
  include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../cmake/deps/dependencies.cmake")
  scfa_target(scfa_codegen KIND INTERFACE FOR "stands for the engine's options, which these libraries ask for")
  set(SCFA_DEPENDENCIES_DIR "${SCFA_DEPENDENCIES_DIR}" PARENT_SCOPE)
endfunction()
