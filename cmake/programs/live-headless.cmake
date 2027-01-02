include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# headless_live, on Windows alone: headless with the live player and the players' network. A program for measurements, as the
# game has the same player inside itself. It takes the game's links (src/netlink), which headless may not import
# (https://github.com/Draiget/scfa-re/issues/717).
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../assets/carried-in-windows-programs/carry-dxc-and-engine-data.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/properties/shipped-program.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../engine/build-info.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../engine/start-order.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/live-player-sources.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/replay-player-sources.cmake")

function(scfa_add_headless_live)
  scfa_headless_sources(sources)
  scfa_live_player_sources(live_player)
  scfa_shipped_program(headless_live FOR "measures live games: headless with the players' network"
    SOURCES ${sources} ${live_player} EXCLUDE_FROM_ALL)
  if(SCFA_TARGET_ARCH STREQUAL "x64")
    set_target_properties(headless_live PROPERTIES OUTPUT_NAME headless_live_x64)
  endif()
  target_link_libraries(headless_live PRIVATE scfa_sim scfa_netchannel scfa_monocypher scfa_netlink)
  scfa_links_commit(headless_live BECAUSE "a player of the server for measurements, whose answers name the commit")
  scfa_carry_dxc_and_engine_data(headless_live)
  target_compile_definitions(headless_live PRIVATE SCFA_SERVER_MODE=1 SCFA_HEADLESS_NET=1 SCFA_HEADLESS_LIVE=1)
  scfa_check_start_order(headless_live)
endfunction()
