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
  set(_scfa_probe_sources
    "${PROJECT_SOURCE_DIR}/tools/server-probe/ProbeMain.cpp"
    "${PROJECT_SOURCE_DIR}/tools/server-probe/ProbeRebuild.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/RoomScriptData.cpp"
    "${PROJECT_SOURCE_DIR}/src/headless/SessionLoad.cpp"
    "${PROJECT_SOURCE_DIR}/src/headless/ReplayLuaState.cpp")
  # On Windows the simulation cut leaves the remote client out (cmake/engine/objects/objects-without-client.cmake);
  # on the other systems scfa_sim already has it (src/remote/sources.cmake, SCFA_REMOTE_CLIENT_SOURCES).
  if(SCFA_PLATFORM_WINDOWS)
    list(APPEND _scfa_probe_sources "${PROJECT_SOURCE_DIR}/src/remote/client/ServerViewClient.cpp")
  endif()
  scfa_target(scfa_server_probe KIND EXECUTABLE
    FOR "tries and measures a server: it joins as a player, without a game" SOURCES
    ${_scfa_probe_sources}
    EXCLUDE_FROM_ALL)
  target_link_libraries(scfa_server_probe PRIVATE "${simulation}" scfa_netchannel scfa_monocypher)
  target_compile_definitions(scfa_server_probe PRIVATE SCFA_SERVER_MODE=1)
endfunction()
