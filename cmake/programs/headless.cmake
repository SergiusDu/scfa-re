include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# headless, the game without a picture: it plays a recorded game, or a live one as one of its players.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../engine/gates/nan-sign.cmake")

# The headless replay runner on Linux: headless/sources.cmake on every scfa_sim object, as on
# Windows (a plain Lua state for sync packets and launch configs, no window-shell entry, no
# userInit.lua). Linux has one architecture, so the file is `headless`, without the
# Windows x64 build's `_x64`.
function(scfa_add_headless)
  include("${PROJECT_SOURCE_DIR}/src/headless/sources.cmake")
  set(_scfa_headless_files "")
  foreach(_src IN LISTS SCFA_HEADLESS_SOURCES)
    list(APPEND _scfa_headless_files "${PROJECT_SOURCE_DIR}/src/${_src}")
  endforeach()
  add_executable(headless ${_scfa_headless_files}
    "${PROJECT_SOURCE_DIR}/src/headless/ReplayTargetAudit.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/SeatIntake.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/RoomRelay.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/RoomScriptData.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/RoomSignaller.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/ServerNet.cpp"
    "${PROJECT_SOURCE_DIR}/src/server/ServerViews.cpp"
  )
  target_compile_definitions(headless PRIVATE SCFA_HEADLESS_NET=1)
  target_link_libraries(headless PRIVATE scfa_netchannel scfa_monocypher)
  target_link_libraries(headless PRIVATE scfa_sim)
  scfa_check_start_order(headless)
  scfa_check_memory_functions(headless)
  target_compile_definitions(headless PRIVATE SCFA_SERVER_MODE=1)
  scfa_check_nan_sign(headless)
  if(SCFA_HEADLESS_LIVE)
    target_link_libraries(headless PRIVATE scfa_netlink)
    target_compile_definitions(headless PRIVATE SCFA_HEADLESS_LIVE=1)
    # The game looks for the simulating program beside itself under this name (moho/app/SimulateStart.cpp).
    add_custom_command(TARGET headless POST_BUILD
      COMMAND "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:headless>" "$<TARGET_FILE_DIR:headless>/headless_live"
      VERBATIM)
  endif()
endfunction()
