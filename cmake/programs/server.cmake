include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The dedicated server, and the programs that talk to it: a client of its control API and a player without a game.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../assets/carried-in-windows-programs/carry-dxc-and-engine-data.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/properties/shipped-program.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../engine/start-order.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../engine/lua-handler-sizes.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../engine/build-info.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../engine/gates/nan-sign.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/player-without-a-game.cmake")

# What Windows alone has. A player's own game hosts server games there ("On my PC" in the launcher starts the server from the
# game's folder), so a 64-bit build makes it (build.ps1 copies it beside the game), and a 32-bit one only when it is asked for.
function(_scfa_finish_server_on_windows)
  set_target_properties(server PROPERTIES OUTPUT_NAME "server${SCFA_PROGRAM_SUFFIX}")
  if(SCFA_ARCH_X86)
    set_target_properties(server PROPERTIES EXCLUDE_FROM_ALL ON)
  endif()
  target_link_libraries(server PRIVATE psapi)
  # The simulation's own hooks are in the engine's data, and a release ships the server without a folder `scfa`.
  scfa_carry_dxc_and_engine_data(server)
endfunction()

# The dedicated server (plan D2): the sim, and what `headless` shares for loading a game.
function(scfa_add_server)
  scfa_shipped_program(server START_ORDER FOR "the dedicated server: the simulation of one game, and a view of it for each player" SOURCES
    "${PROJECT_SOURCE_DIR}/src/server/ServerMain.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/ControlChannel.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/ControlListener.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/RestListener.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/ArmyBoard.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/ReplayLog.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/ObserverListener.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/LiveReplaySender.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/SeatIntake.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/RoomRelay.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/RoomScriptData.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/RoomSignaller.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/HostedLaunch.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/LobbyHandoff.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/ServerNet.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/ServerViews.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/EffectOpEncoder.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/EffectOpRouter.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/EffectOpRecorder.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/RecoveryFeed.cpp"
    "${PROJECT_SOURCE_DIR}/src/headless/GameWindow.cpp"
    "${PROJECT_SOURCE_DIR}/src/headless/SessionLoad.cpp"
    "${PROJECT_SOURCE_DIR}/src/headless/ReplayLuaState.cpp"
    "${PROJECT_SOURCE_DIR}/src/headless/StateDigest.cpp"
    "${PROJECT_SOURCE_DIR}/src/update/Utf8Path.cpp"
  )
  target_link_libraries(server PRIVATE scfa_sim scfa_netchannel scfa_monocypher)
  target_compile_definitions(server PRIVATE SCFA_SERVER_MODE=1)
  scfa_links_commit(server BECAUSE "people get it, and its reports name the commit")
  scfa_check_start_order(server)
  if(NOT SCFA_PLATFORM_WINDOWS)
    scfa_check_nan_sign(server)
  endif()
  if(SCFA_PLATFORM_WINDOWS)
    _scfa_finish_server_on_windows()
    scfa_add_server_probe(scfa_sim_whole)
    return()
  endif()
  scfa_check_memory_functions(server)
  scfa_check_lua_handler_sizes(server)

  # Plan WP17.2: a client of the control API, for operators and tests.
  scfa_target(scfa_server_control KIND EXECUTABLE FOR "a client of the server's control API, for operators and tests"
    SOURCES "${PROJECT_SOURCE_DIR}/tools/server-control/ControlMain.cpp"
      "${PROJECT_SOURCE_DIR}/src/server/ControlChannel.cpp"
    EXCLUDE_FROM_ALL)
  target_include_directories(scfa_server_control PRIVATE "${PROJECT_SOURCE_DIR}/src")
  target_link_libraries(scfa_server_control PRIVATE scfa_netchannel scfa_monocypher)
  scfa_ours(scfa_server_control)

  scfa_add_server_probe(scfa_sim_whole)
endfunction()
