include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Plays what was recorded of a player's own units through each way to show them ahead (tools/predict-replay).
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/properties/shipped-program.cmake")

# It needs nothing of the simulation.
function(scfa_add_predict_replay)
  scfa_shipped_program(scfa_predict_replay
    FOR "compares the ways to show a player's own units ahead, on what was recorded" SOURCES
    "${PROJECT_SOURCE_DIR}/tools/predict-replay/PredictReplayMain.cpp"
    "${PROJECT_SOURCE_DIR}/tools/predict-replay/PredictReplayCore.cpp"
    "${PROJECT_SOURCE_DIR}/src/remote/client/OwnUnitPredictor.cpp"
    "${PROJECT_SOURCE_DIR}/src/remote/client/InterpBuffer.cpp"
    "${PROJECT_SOURCE_DIR}/src/remote/client/BeatSynthesis.cpp"
    "${PROJECT_SOURCE_DIR}/src/remote/client/PredictRoute.cpp"
    "${PROJECT_SOURCE_DIR}/src/remote/client/PredictSteering.cpp"
    "${PROJECT_SOURCE_DIR}/src/remote/wire/Quantize.cpp"
    "${PROJECT_SOURCE_DIR}/src/remote/wire/PathLane.cpp"
    "${PROJECT_SOURCE_DIR}/src/remote/net/Datagram.cpp"
    EXCLUDE_FROM_ALL)
  target_include_directories(scfa_predict_replay PRIVATE "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/tools/predict-replay")
  target_link_libraries(scfa_predict_replay PRIVATE scfa_codegen)
  scfa_ours(scfa_predict_replay)
endfunction()
