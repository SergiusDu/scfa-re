include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The replay player, which headless and the game share: the sources of headless, with or without its own start.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

# Sets <out> to the sources of headless, by their whole paths. Those of a game on a server are left out of a Windows build
# without SCFA_SERVER_MODE; the other systems always have them.
function(scfa_headless_sources out)
  include("${PROJECT_SOURCE_DIR}/src/headless/sources.cmake")
  scfa_read_headless_sources()
  set(sources ${SCFA_HEADLESS_SOURCES} ${SCFA_HEADLESS_RECORDING_SOURCES})
  if(SCFA_PLATFORM_WINDOWS AND NOT SCFA_SERVER_MODE)
    list(REMOVE_ITEM sources ${SCFA_HEADLESS_SERVER_SOURCES})
  endif()
  list(TRANSFORM sources PREPEND "${PROJECT_SOURCE_DIR}/src/")
  set(${out} "${sources}" PARENT_SCOPE)
endfunction()

# Sets <out> to the same for the game, whose replay viewer starts the game again with `/replaykeyframes`, to prepare
# keyframes ahead without a window (src/moho/sim/ReplayTimeline.cpp): the game's start stands in the place of headless's.
# What reads a .fafreplay the game has from scfa_online already.
function(scfa_replay_player_of_game_sources out)
  scfa_headless_sources(sources)
  scfa_read_headless_sources()
  list(TRANSFORM SCFA_HEADLESS_RECORDING_SOURCES PREPEND "${PROJECT_SOURCE_DIR}/src/" OUTPUT_VARIABLE recordings)
  list(REMOVE_ITEM sources "${PROJECT_SOURCE_DIR}/src/headless/HeadlessEntry.cpp" ${recordings})
  set(${out} "${sources}" "${PROJECT_SOURCE_DIR}/src/headless/GameEntry.cpp" PARENT_SCOPE)
endfunction()
