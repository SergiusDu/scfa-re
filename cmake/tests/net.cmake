# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The tests of the net: lobby, lockstep, game servers and FAF: one row for each program, read on every system.
# cmake/base/marks/test.cmake says what the words mean.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests

scfa_test(net_robustness PROGRAM scfa_net_tests LABEL Existing ENGINE client
  BREAKS "a broken or hostile packet stops the game or its lobby"
  SOURCES tests/net/NetRobustnessTests.cpp tests/net/NetlinkAdapterTests.cpp
  ONLY client
  ON server-mode DEFINES SCFA_SERVER_MODE=1)

scfa_test(net_peer_transport PROGRAM scfa_peer_transport_tests LABEL Existing ENGINE simulation MAIN own
  BREAKS "players behind a relay lose each other: a connector no longer finds its way through a peer transport"
  SOURCES tests/net/PeerTransportTests.cpp)

scfa_test(netmodel LABEL Net ENGINE none
  BREAKS "the network model's equations give different results from their sample draws"
  SOURCES tests/netmodel/DistTests.cpp tests/netmodel/ModelTests.cpp
  LIBRARIES scfa_netmodel_core
  ONLY windows linux macos BECAUSE "the model is a host tool without an Android application")

scfa_test(platform_net LABEL Net ENGINE simulation
  BREAKS "the lockstep transport waits for a socket that has long been ready, or misses that it was closed"
  SOURCES tests/net/PlatformNetTests.cpp)

scfa_test(lobby_wire LABEL Net ENGINE simulation
  BREAKS "a player on Windows cannot read what the lobby of another system tells about a new player"
  SOURCES tests/net/MatchLobbyWireTests.cpp)

scfa_test(carry_choice LABEL Net ENGINE simulation
  BREAKS "two players disagree about who simulates for whom in a game where slow computers are carried"
  SOURCES tests/net/CarryChoiceTests.cpp tests/net/CarryPlanTests.cpp tests/net/StateVoteTests.cpp)

scfa_test(session_save_transfer LABEL Net ENGINE simulation
  BREAKS "a multiplayer save does not reach the player who lacks it, or arrives damaged"
  SOURCES tests/net/SessionSaveTransferTests.cpp)

scfa_test(net_tcp_stream PROGRAM scfa_tcp_stream_tests LABEL Net ENGINE simulation
  BREAKS "the launcher's link or the stream of a live replay loses or repeats bytes"
  SOURCES tests/net/TcpStreamTests.cpp)

scfa_test(net_fast_retransmit PROGRAM scfa_fast_retransmit_tests LABEL Existing ENGINE simulation
  BREAKS "a lost packet holds the game until the slow timer sends it again"
  SOURCES tests/net/FastRetransmitTests.cpp)

scfa_test(net_game_channel PROGRAM scfa_game_channel_tests LABEL Net ENGINE simulation
  BREAKS "the game's streams arrive out of order, or do not end, over the net channel"
  SOURCES tests/net/GameChannelTests.cpp)

scfa_test(net_udp_connector_lifetime PROGRAM scfa_udp_connector_lifetime_tests LABEL Net ENGINE simulation
  BREAKS "leaving a lobby crashes, or leaves the port taken for the next one"
  SOURCES tests/net/UdpConnectorLifetimeTests.cpp)

scfa_test(net_lobby_join PROGRAM scfa_lobby_join_tests LABEL Net ENGINE simulation
  BREAKS "a player on a bad line cannot join a lobby, or stands in it twice"
  SOURCES tests/net/LobbyJoinTests.cpp
  LIBRARIES scfa_netlink
  ONLY netlink)

scfa_test(netlink LABEL Existing ENGINE none MAIN own PARTS 4 # most of its time is waiting
  BREAKS "two players behind routers cannot link: the signals, the addresses or the pairing with a relay are wrong"
  SOURCES tests/netlink/NetlinkTests.cpp tests/netlink/SteamPathTests.cpp tests/netlink/RelayPairingTests.cpp tests/netlink/GameCountersTests.cpp
    tests/netlink/ThreadPlacerTests.cpp tests/netlink/DelayedSenderTests.cpp tests/netlink/RelayPairingProbe.c
  LIBRARIES scfa_netlink
  FIRST "connections that begin, break and come back, more than a minute in all"
  # The program's one thread for delayed copies is placed by the first case that uses it: each of these has a process of its own.
  LEAVES *.DelayedCopyCloseFromAnotherThreadWaitsForThePlacer *.DelayedCopyPlacerClosingItsOwnLinkSkipsTheSend
    *.TheJuiceThreadAndTheDelayedSenderArePlaced
  ONLY netlink
  ON others ARGUMENTS --bind 127.0.0.1 BECAUSE
    "a firewall there can drop what comes to all addresses, and macOS asks the user first")

scfa_test_cases(netlink_TheJuiceThreadAndTheDelayedSenderArePlaced OF netlink LABEL Existing RUNS_ONLY_HERE
  BREAKS "the threads of a link run on slow processors, and a game with far players stutters"
  CASES *.TheJuiceThreadAndTheDelayedSenderArePlaced)

scfa_test_cases(netlink_DelayedCopyCloseFromAnotherThreadWaitsForThePlacer OF netlink LABEL Existing RUNS_ONLY_HERE
  BREAKS "leaving a game waits for ever, or uses a link that is gone, while the thread for delayed copies starts"
  CASES *.DelayedCopyCloseFromAnotherThreadWaitsForThePlacer)

scfa_test_cases(netlink_DelayedCopyPlacerClosingItsOwnLinkSkipsTheSend OF netlink LABEL Existing RUNS_ONLY_HERE
  BREAKS "a delayed copy is sent over a link that was closed while its thread was placed"
  CASES *.DelayedCopyPlacerClosingItsOwnLinkSkipsTheSend)

scfa_test(effect_op_encoder LABEL Headless ENGINE none
  BREAKS "in a game on a server the effects of a view are missing, doubled or at another unit"
  SOURCES tests/server/EffectOpEncoderTests.cpp tests/server/EffectOpRouterTests.cpp
    tests/server/EffectLaneApplierTests.cpp src/server/EffectOpEncoder.cpp src/server/EffectOpRouter.cpp
    src/remote/wire/EffectLane.cpp src/remote/client/EffectLaneApplier.cpp)

scfa_test(interp_buffer LABEL Headless ENGINE none
  BREAKS "in a game on a server the units jump or stand still between two views"
  SOURCES tests/remote/InterpBufferTests.cpp tests/remote/OrderKeeperTests.cpp src/remote/client/InterpBuffer.cpp src/remote/client/BeatSynthesis.cpp
    src/remote/client/DisplayModel.cpp src/remote/client/BeatClock.cpp)

scfa_test(own_unit_predictor LABEL Headless ENGINE none
  BREAKS "in a game on a server a player's own units answer late, or slide back"
  SOURCES tests/remote/OwnUnitPredictorTests.cpp tests/remote/WalkPhaseTests.cpp tests/remote/PredictRouteTests.cpp
    src/remote/client/OwnUnitPredictor.cpp src/remote/client/PredictRoute.cpp src/remote/client/PredictSteering.cpp
    src/remote/client/BeatSynthesis.cpp)

scfa_test(predict_replay LABEL Headless ENGINE none
  BREAKS "a recorded game tells the wrong thing about how well a player's own units are shown ahead"
  SOURCES tests/remote/PredictReplayTests.cpp tools/predict-replay/PredictReplayCore.cpp
    src/remote/client/OwnUnitPredictor.cpp src/remote/client/InterpBuffer.cpp src/remote/client/BeatSynthesis.cpp
    src/remote/client/PredictRoute.cpp src/remote/client/PredictSteering.cpp src/remote/wire/Quantize.cpp
    src/remote/wire/PathLane.cpp src/remote/net/Datagram.cpp
  INCLUDES tools/predict-replay)

scfa_test(server_seat PROGRAM scfa_seat_tests LABEL Server ENGINE simulation
  BREAKS "a player cannot take or keep a seat on a game server, or its control and replay channels fail"
  SOURCES tests/server/SeatTests.cpp tests/server/StandingGameTests.cpp tests/server/FirstBeatWaitTests.cpp tests/server/ControlChannelTests.cpp tests/server/ReplayLogTests.cpp
    tests/server/ArmyBoardTests.cpp tests/server/ListenerLimitTests.cpp tests/server/SaveVoteTests.cpp
    tests/server/RecoveryTests.cpp tests/server/HostedLaunchTests.cpp tests/server/ServerViewsTests.cpp
    src/server/ServerNet.cpp src/server/ServerViews.cpp src/server/EffectOpEncoder.cpp src/server/EffectOpRouter.cpp
    src/server/EffectOpRecorder.cpp src/server/SeatIntake.cpp
    src/server/ArmyBoard.cpp src/server/ObserverListener.cpp src/server/ControlChannel.cpp
    src/server/ControlListener.cpp src/server/RestListener.cpp src/server/ReplayLog.cpp
    src/server/LiveReplaySender.cpp src/server/RoomRelay.cpp src/server/RoomScriptData.cpp
    src/server/RoomSignaller.cpp src/server/RecoveryFeed.cpp src/server/HostedLaunch.cpp src/update/Utf8Path.cpp
    tests/server/LobbyHandoffTests.cpp tests/server/AwayTimeTests.cpp src/server/LobbyHandoff.cpp
  LIBRARIES scfa_netchannel scfa_monocypher
  DEFINES SCFA_SERVER_MODE=1
  ONLY server-mode
  ON windows SOURCES tests/remote/ServerLinkViewTests.cpp BECAUSE "the view of a server's game is a part of the client")

scfa_test(remote_netchannel PROGRAM scfa_netchannel_tests LABEL Existing ENGINE none
  BREAKS "the channel to a game server loses, repeats or reveals data"
  SOURCES tests/remote/net/NetChannelTests.cpp tests/remote/net/StreamCompressionTests.cpp
    tests/remote/net/CarryTunnelTests.cpp
  LIBRARIES scfa_netchannel scfa_monocypher)

scfa_test(remote_gamelink PROGRAM scfa_gamelink_tests LABEL Existing ENGINE none
  BREAKS "the game's packets do not get through the tunnel of a game server"
  SOURCES tests/remote/net/GameLinkTests.cpp tests/remote/net/MeetingTests.cpp
  # These need more addresses than each computer has.
  LEAVES Existing_GameLink.AllowlistAndAddressLimits GameLinkIpv6.OverIpv6Loopback GameLinkIpv6.DualStackTakesIpv4
    GameLinkIpv6.AnswersFromTheAddressAskedOnIpv4Any GameLinkIpv6.AnswersFromTheAddressAskedOnDualStackAny
  LIBRARIES scfa_netchannel scfa_monocypher)

scfa_test_cases(remote_gamelink_addresses OF remote_gamelink LABEL Existing
  BREAKS "a game server lets a stranger in, or answers from another address than the one that was asked"
  EACH_RUN "which addresses this computer has, no file says"
  CASES left)

scfa_test(remote_wire PROGRAM scfa_remote_tests LABEL Existing ENGINE simulation
  BREAKS "a message between a game and its server is read as something else than was sent"
  READS tools/sync-routing/policy
  SOURCES tests/remote/WireTests.cpp tests/remote/ViewJobsTests.cpp tests/remote/EffectHostingTests.cpp tests/remote/LaunchPathTests.cpp
    tests/remote/UnknownContactsTests.cpp tests/remote/FirstTargetsTests.cpp
    tests/remote/GuessRouteTests.cpp
    tests/remote/CommandCookiesTests.cpp
    tests/remote/SyncPolicyTests.cpp tests/remote/ViewAuditTests.cpp tests/remote/CommandLaneTests.cpp
    tests/remote/DecalSoundLaneTests.cpp tests/remote/PathLaneTests.cpp tests/remote/AnimationTracksTests.cpp
    tests/remote/PoseTrackerTests.cpp tests/remote/ShotLeadTests.cpp tests/remote/StateDigestTests.cpp
    tests/remote/BotTeamViewTests.cpp src/headless/BotTeamView.cpp src/headless/BotObsText.cpp
    tests/remote/ContentNamesTests.cpp src/server/EffectOpEncoder.cpp src/server/EffectOpRecorder.cpp
    src/headless/StateDigest.cpp
    tests/remote/SpyHeldPropsTests.cpp
  DEFINES SCFA_SERVER_MODE=1
  ONLY server-mode)

scfa_test(netcore LABEL Net ENGINE simulation
  BREAKS "names, addresses or statistics of the network layer are wrong, or a player cannot come back into a game"
  SOURCES tests/netcore/NetCoreTests.cpp tests/netcore/NetStampTests.cpp
  ARGUMENTS /rejoinoffer /rejoinkeyfile "${PROJECT_BINARY_DIR}/rejoin_test_seat.key")

scfa_test_module(scfa_fake_steamclient FOR "stands for Steam's client library in the test online"
  SOURCES tests/online/FakeSteamClient.cpp
  LIBRARIES $<$<PLATFORM_ID:Windows>:ws2_32> # its networking (FakeSteamNetworking.h)
  DEFINES _CRT_SECURE_NO_WARNINGS)
scfa_test_module(scfa_fake_steamoverlay FOR "stands for Steam's overlay in the test online"
  SOURCES tests/online/FakeSteamOverlay.cpp)

scfa_test(online LABEL Online ENGINE none PARTS 4 # most of its time is waiting
  BREAKS "a player cannot sign in to FAF, or the lobby shows wrong games and downloads"
  # These ask for an address or a program of this computer, or for a server, a key or a file that a person names in a variable.
  LEAVES HostReach.PublicStunServersAnswer HostReach.TheRouterAnswersAForwardRequest HostedGame.RealServerOpensItsLobbyAndEnds
    OnlineFafUid.MakesAUniqueIdWithTheBuiltInKey OnlineFafUid.ReadsThisComputerAsFafUidDid
    OnlineHttp.ReachesAnIpv6AddressWithAPort Share.FiveWrongPinsShutOutTheirAddressAlone
    Share.StrangersConnectionsDontKeepAPhoneOut Share.StopsAfterManyWrongPinsFromEverywhere OnlinePlatformProcess.*
  SOURCES tests/online/OnlineTests.cpp tests/online/SteamNetworkTests.cpp tests/online/ReplayFileTests.cpp tests/online/MasterRoomsTests.cpp tests/online/GameWindowTests.cpp tests/online/LauncherHandoffTests.cpp tests/online/DiscordPresenceTests.cpp
    tests/online/HostedGameTests.cpp tests/online/UpdateRulesTests.cpp tests/online/SimulatingProgramTests.cpp
    tests/online/HostReachTests.cpp tests/online/MapGeneratorTests.cpp src/moho/app/MapGenerator.cpp
    tests/online/FetchedFilesTests.cpp src/moho/app/FetchedFiles.cpp tests/online/KeptReplaysTests.cpp
    src/moho/app/KeptReplays.cpp tests/online/ResumableDownloadTests.cpp tests/online/SteamLinkTests.cpp
    tests/online/PhoneShareTests.cpp tests/online/QrCodeTests.cpp tests/online/LanFilesTests.cpp
    src/moho/app/SharedMods.cpp tests/online/LiveOptionsTests.cpp src/headless/LiveOptions.cpp src/headless/GameWindow.cpp
    src/headless/ReplayFile.cpp
    tests/online/NewFileTests.cpp tests/online/ProcessStartTests.cpp tests/online/SteamInvitesTests.cpp
    tests/online/RunningMatchTests.cpp tests/online/ReturnPlanTests.cpp tests/online/ServerReturnTests.cpp
  READS tests/samples
  LIBRARIES scfa_online scfa_update scfa_mbedtls scfa_zlib scfa_zstd
  NEEDS scfa_fake_steamclient scfa_fake_steamoverlay
  FIRST "answers and silences of the network, more than a minute in all"
  ONLY online
  ON others SOURCES tests/online/TlsThreadingTests.cpp BECAUSE
    "the library for safe links runs on threads there, and WinHTTP does it on Windows"
  ON linux SOURCES tests/online/InterruptedSaveTests.cpp BECAUSE
    "it plays a file system that loses power, which only the kernel of a Linux computer lets a test do")

scfa_test_cases(online_asks_this_computer OF online LABEL Online
  BREAKS "a player's phone gets no files over the home network, or the launcher starts no other program"
  EACH_RUN "the addresses and programs of this computer stand in no file"
  CASES left)

scfa_test_path(online stand-in-steam-client "$<TARGET_FILE:scfa_fake_steamclient>")
scfa_test_path(online stand-in-steam-overlay "$<TARGET_FILE:scfa_fake_steamoverlay>")

scfa_test(server_speed_watch PROGRAM scfa_server_tests LABEL Net ENGINE none
  BREAKS "a game server on Linux overlooks that it is too slow, or leaves its firewall rules behind"
  SOURCES tests/server/SpeedWatchTests.cpp tests/server/NftablesTests.cpp
  LIBRARIES scfa_netchannel scfa_monocypher
  ONLY others BECAUSE "the firewall and the clock that it watches are of Linux")

scfa_test_file(netlink FILE tests/netlink/RelayPairingProbe.c
  INCLUDES "${SCFA_DEPENDENCIES_DIR}/libjuice/src" "${SCFA_DEPENDENCIES_DIR}/libjuice/include/juice")
