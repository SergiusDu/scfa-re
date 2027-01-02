# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The tests of the simulation, and the replays of it: one row for each program, read on every system.
# cmake/base/marks/test.cmake says what the words mean.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests

scfa_test(replay_scan LABEL Existing ENGINE simulation
  BREAKS "reading the length of a replay moves its stream, or the viewer saves too many moments"
  SOURCES tests/replay/ReplayScanTests.cpp)

scfa_test(replay_playback LABEL Replay ENGINE none
  BREAKS "a recorded game no longer plays to the same checksums"
  READS tests/replay/zoo
  EACH_RUN "it starts another program"
  SOURCES tests/replay/ReplayPlaybackTests.cpp
  NEEDS headless
  ON server-mode DEFINES SCFA_HEADLESS_SERVER_MODE=1)
scfa_test_path(replay_playback headless "$<TARGET_FILE:headless>")

scfa_test(tread_rotation_guard PROGRAM scfa_tread_rotation_tests LABEL Existing ENGINE simulation
  BREAKS "the tracks of a tank stand still or run backwards while it turns in place"
  SOURCES tests/tread_rotation/RotationRepairTests.cpp)

scfa_test(recon_scroll_packet LABEL Existing ENGINE simulation
  BREAKS "a radar blip shows wrong tracks, or a multiplayer save loses its health"
  SOURCES tests/sim/ReconScrollPacketTests.cpp)

scfa_test(allied_range_rings LABEL Sim ENGINE simulation
  BREAKS "the range rings of an ally's units are missing or stay when they should go"
  SOURCES tests/sim/AlliedRangeRingsTests.cpp)

scfa_test(numa_node_search LABEL Sim ENGINE none
  BREAKS "a computer with many processors starts the game on processors that are not there"
  SOURCES tests/sim/NumaNodeSearchTests.cpp)

scfa_test(default_skeleton_archive LABEL Sim ENGINE simulation
  BREAKS "a save with a unit without bones of its own cannot be loaded"
  SOURCES tests/sim/DefaultSkeletonArchiveTests.cpp)

scfa_test(pose_spare LABEL Sim ENGINE simulation
  BREAKS "a unit is drawn in the pose of another, as its memory was used again too early"
  SOURCES tests/sim/PoseSpareTests.cpp)

scfa_test(sim_block_lane LABEL Sim ENGINE simulation
  BREAKS "which formation a unit remembers depends on a thread, and players go out of step"
  SOURCES tests/sim/SimBlockLaneTests.cpp)

scfa_test(builder_arm_job LABEL Sim ENGINE simulation
  BREAKS "a builder's arm runs a script on a worker, and players go out of step"
  SOURCES tests/sim/BuilderArmJobTests.cpp)

scfa_test(transport_preorders PROGRAM scfa_transport_preorder_tests LABEL Sim ENGINE client
  BREAKS "units dropped by a transport forget the order that they were given in the air"
  SOURCES tests/sim/TransportPreOrdersTests.cpp
  ONLY client)

scfa_test(jobstream LABEL Sim ENGINE simulation
  BREAKS "the simulation waits for ever for a worker that is busy with something else"
  SOURCES tests/sim/JobStreamTests.cpp)

scfa_test(worker_order LABEL Sim ENGINE simulation
  BREAKS "a parallel phase whose result hangs on the order of its pieces is not found, and players go out of step"
  SOURCES tests/sim/WorkerOrderTests.cpp)

scfa_test(collector_pool LABEL Sim ENGINE simulation
  BREAKS "collecting the scripts' memory on several threads frees something in use, or never ends"
  SOURCES tests/sim/CollectorPoolTests.cpp tests/sim/WorkerPoolStartTests.cpp tests/sim/UserWorkerPoolTests.cpp
  ON others SOURCES src/moho/app/UserWorkerPool.cpp BECAUSE "the POSIX simulation excludes the client worker pool")

scfa_test(sim_checksum_message LABEL Sim ENGINE none
  BREAKS "headless overlooks a desync, as it no longer knows the game's own words for it"
  SOURCES tests/sim/SimChecksumMessageTests.cpp)

scfa_test(sim_load_trace LABEL Sim ENGINE simulation
  BREAKS "the record of what loads the simulation has wrong numbers or lines"
  SOURCES tests/sim/SimLoadTraceTests.cpp)

scfa_test(sim_probe_curve LABEL Sim ENGINE simulation
  BREAKS "the lobby shows an old or wrong speed of this computer"
  SOURCES tests/sim/SimProbeCurveTests.cpp tests/sim/SimProbePumpTests.cpp tests/sim/SimProbeMeasureTests.cpp
    src/headless/SimProbeCurve.cpp src/headless/SimProbeMeasure.cpp)

scfa_test(replay_mod_check LABEL Sim ENGINE simulation
  BREAKS "a replay is played with other mods than it was recorded with, and desyncs"
  SOURCES tests/sim/ReplayModCheckTests.cpp src/headless/ReplayModCheck.cpp)

scfa_test(keyframe_file LABEL Sim ENGINE none
  BREAKS "a damaged moment of a replay is taken for a whole one, and the viewer crashes on a jump"
  SOURCES tests/sim/KeyframeFileTests.cpp src/headless/KeyframeFile.cpp
  ON windows SOURCES src/moho/sim/SimKeyframeHeader.cpp LIBRARIES scfa_zstd BECAUSE
    "the workflow of the commands builds it, which has no time for the engine"
  ON others ENGINE simulation BECAUSE "the stand-ins for the types of Windows come with it")

scfa_test(sim_speed_predict LABEL Sim ENGINE simulation
  BREAKS "the lobby predicts another speed of the game than the tool it was measured with"
  SOURCES tests/sim/SimSpeedPredictTests.cpp tests/sim/SimSpeedWorkerTests.cpp tests/sim/SimSpeedCompactTests.cpp tests/sim/SimSpeedReportTests.cpp src/headless/SimSpeedPredict.cpp
    src/headless/SimSpeedReport.cpp src/headless/SimProbeCurve.cpp src/headless/SimSpeedWorker.cpp
    src/headless/SimSpeedCompact.cpp)

scfa_test(queue_reorder LABEL Sim ENGINE none
  BREAKS "doing a queued order first drops or doubles another one"
  SOURCES tests/sim/QueueReorderPlanTests.cpp src/moho/ui/QueueReorderPlan.cpp)

scfa_test(script_order_route LABEL Sim ENGINE none
  BREAKS "an order from a script goes to the wrong units, or a factory loses its rally point"
  SOURCES tests/sim/ScriptOrderRouteTests.cpp)

scfa_test(water_bodies LABEL Sim ENGINE none
  BREAKS "a lake of a map is filled to a wrong height or runs out over the ground"
  SOURCES tests/sim/WaterBodiesTests.cpp src/moho/sim/WaterBodies.cpp src/moho/sim/WaterRivers.cpp)

scfa_test(water_rivers LABEL Sim ENGINE none
  BREAKS "a river flows uphill, stands still or has falls where none are"
  SOURCES tests/sim/WaterRiversTests.cpp src/moho/sim/WaterBodies.cpp src/moho/sim/WaterRivers.cpp)

scfa_test(water_bodies_map LABEL Sim ENGINE simulation
  BREAKS "a unit on a map with several waters is taken to be under water on land, or the other way round"
  SOURCES tests/sim/WaterBodiesMapTests.cpp)

scfa_test(cluster_build LABEL Sim ENGINE simulation
  BREAKS "finding a path over ground with many crossings writes beyond its memory"
  SOURCES tests/sim/ClusterBuildTests.cpp)

scfa_test(path_reached_nodes LABEL Sim ENGINE simulation
  BREAKS "a unit takes another path than the full search gives, and players desync"
  SOURCES tests/sim/PathReachedNodesTests.cpp
    tests/sim/PathCapProofTests.cpp tests/sim/PathPassAheadTests.cpp tests/sim/OccupancyRowsTests.cpp
    tests/sim/PathQueuePassTests.cpp)

scfa_test(intel_grid_deferred LABEL Sim ENGINE simulation
  BREAKS "radar and vision depend on which thread was first, and players desync"
  SOURCES tests/sim/IntelGridDeferredTests.cpp)

scfa_test(task_stage LABEL Sim ENGINE simulation
  BREAKS "sleeping units do not wake, or cost time in each beat although nothing changed"
  SOURCES tests/sim/SteeringSleepTests.cpp tests/sim/ArmyStatsTests.cpp tests/sim/SimConVarTextTests.cpp tests/sim/ShieldDamageTests.cpp tests/sim/EndedOrderTests.cpp tests/sim/EffectStepsTests.cpp tests/sim/EffectInputsTests.cpp tests/sim/TaskStageTests.cpp
    tests/sim/FallenTreeSleepTests.cpp tests/sim/FireSleepTests.cpp)

scfa_test(sync_walk_chunks LABEL Sim ENGINE simulation
  BREAKS "what changed in a beat reaches the picture in another order or not at all, depending on the number of threads"
  SOURCES tests/sim/SyncWalkChunksTests.cpp
  ONLY 64-bit BECAUSE "32-bit works through its units in one thread, so the cases are not there")

scfa_test(predict_steering LABEL Sim ENGINE simulation
  BREAKS "on a game server a player's own units are shown turning otherwise than the simulation turns them"
  SOURCES tests/sim/PredictSteeringTests.cpp
  ONLY 64-bit BECAUSE "32-bit works through its units in one thread, so the cases are not there")

scfa_test(pose_queue_kept LABEL Sim ENGINE simulation
  BREAKS "a unit stands still or moves in another order than on the other machines, after something woke its parts"
  SOURCES tests/sim/PoseQueueKeptTests.cpp
  ONLY 64-bit BECAUSE "32-bit works through its units in one thread, so the cases are not there")

scfa_test(target_gathers LABEL Sim ENGINE simulation
  BREAKS "a unit shoots at another target than on the other machines, and the game falls apart"
  SOURCES tests/sim/TargetGathersTests.cpp
  ONLY 64-bit BECAUSE "32-bit works through its units in one thread, so the cases are not there")

scfa_test(steering_ahead LABEL Sim ENGINE simulation
  BREAKS "units drive another way than on the other machines, depending on the number of threads"
  SOURCES tests/sim/SteeringAheadTests.cpp
  ONLY 64-bit BECAUSE "32-bit works through its units in one thread, so the cases are not there")

scfa_test(navigators_ahead LABEL Sim ENGINE simulation
  BREAKS "a unit is sent another way than the player ordered, depending on the number of threads"
  SOURCES tests/sim/NavigatorsAheadTests.cpp
  ONLY 64-bit BECAUSE "32-bit works through its units in one thread, so the cases are not there")

scfa_test(unit_tick_split LABEL Sim ENGINE simulation
  BREAKS "a unit that is moved ahead of its turn ends at another place than one that is moved in its turn"
  SOURCES tests/sim/UnitTickSplitTests.cpp
  ONLY 64-bit BECAUSE "32-bit works through its units in one thread, so the cases are not there")

scfa_test(unit_ticks_ahead LABEL Sim ENGINE simulation
  BREAKS "a unit keeps a move that was worked out before something changed, and the game falls apart"
  SOURCES tests/sim/UnitTicksAheadTests.cpp
  ONLY 64-bit BECAUSE "32-bit works through its units in one thread, so the cases are not there")

scfa_test(recon_tick_ahead LABEL Sim ENGINE simulation
  BREAKS "an army sees other units than on the other machines, depending on the number of threads"
  SOURCES tests/sim/ReconTickAheadTests.cpp
  ONLY 64-bit BECAUSE "32-bit works through its units in one thread, so the cases are not there")


scfa_test(wld_session_loader LABEL Sim ENGINE simulation
  BREAKS "after a map that could not be loaded the next game does not start, or keeps parts of the last"
  SOURCES tests/sim/WldSessionLoaderTests.cpp tests/sim/MapFileLimitsTests.cpp
    tests/sim/SimDriverStateTests.cpp
  ON windows SOURCES tests/sim/WldSessionEndTests.cpp tests/sim/LoadedGroupsTests.cpp tests/sim/ReplayLaunchTests.cpp
    tests/sim/ReplayRecordingTests.cpp BECAUSE "the end of a session, its groups and its replay are parts of the client")

scfa_test(build_reach LABEL Sim ENGINE simulation
  BREAKS "with Build From Range an engineer walks to a place where it cannot build, or walks although it could build"
  SOURCES tests/sim/BuildReachTests.cpp)

scfa_test(unit_rule_fixes PROGRAM scfa_unit_rule_fix_tests LABEL Sim ENGINE simulation
  BREAKS "units that assist each other in a circle stop the game, or an order without a place is taken for one"
  SOURCES tests/sim/OrderPlacesTests.cpp tests/sim/BadValueTests.cpp tests/sim/UnitRuleFixTests.cpp)

scfa_test(planned_factory_preorders LABEL Sim ENGINE client
  BREAKS "orders given to a factory that is only planned are lost or go to another"
  SOURCES tests/sim/PlannedFactoryPreOrdersTests.cpp
  ONLY client)

scfa_test(build_placement LABEL Sim ENGINE client
  BREAKS "a building can be placed where the simulation refuses it, or not where it allows it"
  SOURCES tests/sim/BuildPlacementTests.cpp tests/sim/BuildSnapTests.cpp tests/ui/BuildDragLineTests.cpp
  ONLY client)

scfa_test(user_command_queue LABEL Sim ENGINE client
  BREAKS "the interface shows an old or wrong queue of a unit's orders"
  SOURCES tests/sim/UserCommandQueueTests.cpp
  ONLY client)

scfa_test(x87_fma LABEL Sim ENGINE none
  BREAKS "on a processor with a fused multiply-add the simulation computes another number than the original game"
  SOURCES tests/x87_soft/X87FmaTests.cpp INCLUDES "${_scfa_hard_cases}"
  ONLY x64
  ON windows ENGINE simulation SOURCES tests/x87_soft/X87SoftTesting.cpp tools/x87-oracle/X87Cases.cpp
    INCLUDES . tools/x87-oracle BECAUSE "the software is a part of the engine there"
  ON others LIBRARIES scfa_x87_cases BECAUSE "the software is a library of its own there, with the cases beside it")

scfa_test(formation_iunit LABEL Sim ENGINE simulation
  BREAKS "the preview of a formation crashes on units that only the interface has"
  SOURCES tests/ai/FormationInstanceIUnitTests.cpp)

scfa_test(replay_pacing LABEL Sim ENGINE none
  BREAKS "a jump in a replay takes long, or the kept moments fill the memory"
  SOURCES tests/replay/ReplayKeyframePacingTests.cpp)
