include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# A player of a game on a server without a game: for tests and measurements of the server and of `--predict`.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/target.cmake")

# With the simulation <simulation>, as each system names the library that has all of it.
function(scfa_add_server_probe simulation)
  scfa_target(scfa_server_probe KIND EXECUTABLE
    FOR "tries and measures a server: it joins as a player, without a game" SOURCES
    "${PROJECT_SOURCE_DIR}/tools/server-probe/ProbeMain.cpp"
    "${PROJECT_SOURCE_DIR}/tools/server-probe/ProbeRebuild.cpp"
    "${PROJECT_SOURCE_DIR}/src/remote/client/ServerViewClient.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/RoomScriptData.cpp"
    "${PROJECT_SOURCE_DIR}/src/headless/SessionLoad.cpp"
    "${PROJECT_SOURCE_DIR}/src/headless/ReplayLuaState.cpp"
    EXCLUDE_FROM_ALL)
  target_link_libraries(scfa_server_probe PRIVATE "${simulation}" scfa_netchannel scfa_monocypher)
  target_compile_definitions(scfa_server_probe PRIVATE SCFA_SERVER_MODE=1)
endfunction()
