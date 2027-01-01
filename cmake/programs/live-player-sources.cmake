include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The player that simulates a live game for others, and the players' network that it needs: what a program has beside the
# replay player for `--live-match` (src/headless/LiveLockstep.cpp) and `--seats-listen`.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

function(scfa_live_player_sources out)
  set(sources
    headless/ReplayTargetAudit.cpp
    server/SeatIntake.cpp
    server/RoomRelay.cpp
    server/RoomScriptData.cpp
    server/RoomSignaller.cpp
    server/ServerNet.cpp
    server/ServerViews.cpp)
  list(TRANSFORM sources PREPEND "${PROJECT_SOURCE_DIR}/src/")
  set(${out} "${sources}" PARENT_SCOPE)
endfunction()
