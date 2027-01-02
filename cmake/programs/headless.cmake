include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# headless, the game without a picture: it plays a recorded game, or a live one as one of its players.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../assets/carried-in-windows-programs/carry-dxc-and-engine-data.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/properties/shipped-program.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../engine/start-order.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../engine/lua-handler-sizes.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../engine/build-info.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../engine/gates/nan-sign.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../engine/gates/x87-registers.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/live-player-sources.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/replay-player-sources.cmake")

# What Windows alone has. The link fails when headless takes a library of the interface, of drawing or of sound
# (cmake/programs/headless-imports.cmake), so a change of the simulation that reaches for such code stops there.
function(_scfa_finish_headless_on_windows)
  set_target_properties(headless PROPERTIES OUTPUT_NAME "headless${SCFA_PROGRAM_SUFFIX}")
  # The simulation's own hooks are in the engine's data: a game played without a folder `scfa` runs them as the game does.
  scfa_carry_dxc_and_engine_data(headless)
  if(SCFA_SERVER_MODE)
    target_compile_definitions(headless PRIVATE SCFA_SERVER_MODE=1)
  endif()
  set_property(TARGET headless APPEND PROPERTY LINK_DEPENDS
    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/headless-imports.cmake"
    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../options/address-sanitizer.cmake")
  scfa_step(headless_imports DOES "Checking headless's imports: no UI, graphics or audio"
    BECAUSE "the simulation has to run where there is no screen" AFTER headless
    COMMAND "${CMAKE_COMMAND}" "-DREADOBJ=${SCFA_LLVM_ROOT}/bin/llvm-readobj${CMAKE_HOST_EXECUTABLE_SUFFIX}" "-DEXE=$<TARGET_FILE:headless>"
      "-DTRACY=$<BOOL:${SCFA_ENABLE_TRACY}>" "-DASAN=$<BOOL:${SCFA_ASAN}>"
      -P "${PROJECT_SOURCE_DIR}/cmake/programs/headless-imports.cmake")
  if(SCFA_ARCH_X86)
    scfa_check_x87_registers(headless)
  endif()
endfunction()

# Linux, macOS and Android have the live player in headless itself, Windows has a program of its own for it
# (cmake/programs/live-headless.cmake).
function(_scfa_add_live_player_to_headless)
  target_link_libraries(headless PRIVATE scfa_netlink)
  target_compile_definitions(headless PRIVATE SCFA_HEADLESS_LIVE=1)
  # The game looks for the simulating program beside itself under this name (moho/app/SimulateStart.cpp).
  scfa_step(headless DOES "copies itself beside itself as headless_live"
    BECAUSE "the game looks for the simulating program beside itself under this name"
    AFTER headless COMMAND "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:headless>" "$<TARGET_FILE_DIR:headless>/headless_live")
endfunction()

# headless/sources.cmake on every object of the simulation, on each system: a plain Lua state for sync packets and launch
# configs, no window, no userInit.lua.
function(scfa_add_headless)
  scfa_headless_sources(sources)
  if(NOT SCFA_PLATFORM_WINDOWS)
    scfa_live_player_sources(live_player)
    list(APPEND sources ${live_player})
  endif()
  scfa_shipped_program(headless START_ORDER FOR "plays a recorded game, or a live one as one of its players, without a picture"
    SOURCES ${sources})
  if(SCFA_PLATFORM_WINDOWS)
    target_link_libraries(headless PRIVATE scfa_sim)
    if(SCFA_SERVER_MODE) # remote/ContentCheck.cpp reads and writes with the channel's ByteReader and ByteWriter
      target_link_libraries(headless PRIVATE scfa_netchannel)
    endif()
  else()
    target_link_libraries(headless PRIVATE scfa_netchannel scfa_monocypher scfa_sim)
  endif()
  scfa_links_commit(headless BECAUSE "people get it, and its reports name the commit")
  scfa_check_start_order(headless)
  if(SCFA_PLATFORM_WINDOWS)
    _scfa_finish_headless_on_windows()
    return()
  endif()
  scfa_check_memory_functions(headless)
  scfa_check_lua_handler_sizes(headless)
  target_compile_definitions(headless PRIVATE SCFA_HEADLESS_NET=1 SCFA_SERVER_MODE=1)
  scfa_check_nan_sign(headless)
  if(SCFA_HEADLESS_LIVE)
    _scfa_add_live_player_to_headless()
  endif()
endfunction()
