include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The dedicated server, and the programs that talk to it: a client of its control API and a probe.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../engine/gates/nan-sign.cmake")

# The dedicated server (plan D2): the sim, and what `headless` shares for loading a game.
function(scfa_add_server)
  add_executable(server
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
    "${PROJECT_SOURCE_DIR}/src/server/ServerNet.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/ServerViews.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/EffectOpEncoder.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/EffectOpRouter.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/EffectOpRecorder.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/RecoveryFeed.cpp"
    "${PROJECT_SOURCE_DIR}/src/headless/SessionLoad.cpp"
    "${PROJECT_SOURCE_DIR}/src/headless/ReplayLuaState.cpp"
    "${PROJECT_SOURCE_DIR}/src/headless/StateDigest.cpp"
    "${PROJECT_SOURCE_DIR}/src/update/Utf8Path.cpp"
  )
  target_link_libraries(server PRIVATE scfa_sim scfa_netchannel scfa_monocypher)
  scfa_check_nan_sign(server)
  scfa_check_start_order(server)
  scfa_check_memory_functions(server)
  target_compile_definitions(server PRIVATE SCFA_SERVER_MODE=1)

  # Plan WP17.2: a client of the control API, for operators and tests.
  add_executable(scfa_server_control EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tools/server-control/ControlMain.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/ControlChannel.cpp")
  target_include_directories(scfa_server_control PRIVATE "${PROJECT_SOURCE_DIR}/src")
  target_link_libraries(scfa_server_control PRIVATE scfa_netchannel scfa_monocypher)
  scfa_ours(scfa_server_control)

  add_executable(scfa_server_probe EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tools/server-probe/ProbeMain.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/RoomScriptData.cpp"
    "${PROJECT_SOURCE_DIR}/tools/server-probe/ProbeRebuild.cpp"
    "${PROJECT_SOURCE_DIR}/src/headless/SessionLoad.cpp"
    "${PROJECT_SOURCE_DIR}/src/headless/ReplayLuaState.cpp")
  target_link_libraries(scfa_server_probe PRIVATE scfa_sim scfa_netchannel scfa_monocypher)
  target_compile_definitions(scfa_server_probe PRIVATE SCFA_SERVER_MODE=1)
endfunction()
