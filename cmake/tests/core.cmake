# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The tests of the core library, the scripts, saves and what the engine takes from the system: one row for each
# program, read on every system. cmake/base/marks/test.cmake says what the words mean.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests

scfa_test(command_line_quote LABEL Platform ENGINE none
  BREAKS "a folder with a space or a quote in its name reaches the program that the game starts as another word"
  SOURCES tests/platform/CommandLineQuoteTests.cpp
  ON windows LIBRARIES shell32 BECAUSE "its own reader of a command line is the other side"
  ON others ENGINE simulation ARGUMENTS "two words" "a\"b" BECAUSE
    "the shared code asks for the words of the process there")

scfa_test(command_line_words LABEL Startup ENGINE none
  BREAKS "a word of the command line is taken for an option, or a map with a version in its name is not found"
  SOURCES tests/startup/CommandLineWordsTests.cpp)

scfa_test(call_that_may_fault LABEL Platform ENGINE none
  BREAKS "a fault inside a DLL of Direct3D's pictures ends the game, or the next fault finds a broken list of handlers"
  SOURCES tests/platform/CallThatMayFaultTests.cpp src/platform/windows/CallThatMayFault.cpp
  ONLY windows BECAUSE "the other systems report a fault by a signal: tests/platform/FatalSignalTests.cpp")

scfa_test(speed LABEL Platform ENGINE none
  BREAKS "a match runs without what the system gives a game, or keeps it after the match"
  SOURCES tests/speed/SpeedKeeperTests.cpp src/platform/speed/SpeedKeeper.cpp
  ON windows SOURCES tests/speed/SpeedWindowsTests.cpp src/platform/windows/SpeedWindows.cpp BECAUSE
    "each request is read back from Windows"
  ON linux SOURCES tests/speed/SpeedLinuxTests.cpp src/platform/linux/SpeedLinux.cpp src/platform/linux/SystemBus.cpp
    LIBRARIES ${CMAKE_DL_LIBS} NEEDS scfa_stand_in_game_mode
    LINK_OPTIONS "LINKER:--enable-new-dtags" "LINKER:-rpath,${PROJECT_BINARY_DIR}/tests/stand-in-game-mode" BECAUSE
    "GameMode is a service of Linux, and a stand-in for its library answers here")

scfa_test(nan_sign LABEL Platform ENGINE none
  BREAKS "two machines disagree about the sign of a NaN, and their game ends in a desync"
  READS .
  SOURCES tests/platform/NanSignTests.cpp tests/platform/OpenFileTests.cpp tests/platform/NumberTextTests.cpp
    tests/platform/LuaNumberTextTests.cpp
  LIBRARIES scfa_codegen)

scfa_test(sim_math LABEL Existing ENGINE simulation MAIN own
  BREAKS "one result of the simulation's arithmetic differs from the recorded one, and players desync"
  READS tests/sim_math/golden.txt
  SOURCES tests/sim_math/SimMathTests.cpp tests/sim_math/SimKernelTests.cpp tests/sim_math/CrtMathPathTests.cpp
    tests/sim_math/KnownAnswerTests.cpp tests/sim_math/StoredStepsTests.cpp
  ARGUMENTS "${PROJECT_SOURCE_DIR}/tests/sim_math/golden.txt"
  EACH_BUILD "Checking the simulation's arithmetic against tests/sim_math/golden.txt")

scfa_test(math_types LABEL Existing ENGINE simulation MAIN own
  BREAKS "a vector, matrix or quaternion computes something else than recorded, and players desync"
  SOURCES tests/math_types/MathTypesTests.cpp
  ARGUMENTS "${PROJECT_SOURCE_DIR}/tests/math_types/golden.txt"
  EACH_BUILD "Checking the geometry types against tests/math_types/golden.txt")

scfa_test(zip_offset LABEL Existing ENGINE client
  BREAKS "files of an archive of more than 2 GiB are read from the wrong place"
  SOURCES tests/zip/ZipOffsetTests.cpp
  ONLY windows client BECAUSE "its archive of 2 GiB is a sparse file, which NTFS makes on request")

scfa_test(fa_lua_overrides PROGRAM scfa_fa_lua_tests LABEL Zip ENGINE simulation
  BREAKS "the interface scripts that the engine ships replace files of another FAF release than they were made from"
  READS data/fa-lua
  SOURCES tests/zip/ScfaLuaOverridesTests.cpp
  NEEDS scfa_fa_lua_archive "${PROJECT_BINARY_DIR}/fa-lua/scfa-lua.nx2")
scfa_test_path(fa_lua_overrides fa-lua-archive "${PROJECT_BINARY_DIR}/fa-lua/scfa-lua.nx2")

scfa_test(console_trail_seal PROGRAM scfa_console_trail_tests LABEL Console ENGINE none
  BREAKS "a sealed line of the console can be read, or the program that has the key cannot open it"
  SOURCES tests/console/ConsoleTrailSealTests.cpp
  ON windows client ENGINE client SOURCES tests/console/ConsoleTrailHookTests.cpp tests/console/StartupCommandsTests.cpp BECAUSE
    "the hook in the console window and the console of the start are there alone"
  ON others SOURCES src/moho/console/ConsoleTrailSeal.cpp LIBRARIES scfa_monocypher BECAUSE
    "without the engine it needs the file itself")

scfa_test(prefs_threads PROGRAM scfa_prefs_thread_tests LABEL Existing ENGINE simulation
  BREAKS "settings are lost or damaged when two threads write them"
  SOURCES tests/prefs/PrefsThreadTests.cpp tests/prefs/PrefsSaveTests.cpp tests/prefs/CreateFolderTests.cpp)

scfa_test(scm_skeleton LABEL Existing ENGINE simulation
  BREAKS "two threads that load one model get different bones, or it is freed while in use"
  SOURCES tests/resource/ScmSkeletonTests.cpp)

scfa_test(core LABEL Core ENGINE simulation
  BREAKS "a file, stream, log or small helper that the whole engine uses gives a wrong answer"
  SOURCES tests/core/CoreTestSupport.cpp tests/core/ShaderWorkersTests.cpp tests/core/GiveWayTests.cpp tests/core/FreezeWatchTests.cpp tests/core/StreamTests.cpp tests/core/BinaryIoTests.cpp
    tests/core/IoStreamTests.cpp tests/core/HashTests.cpp tests/core/ArchiveTests.cpp tests/core/UtilTests.cpp
    tests/core/StatItemTests.cpp tests/core/ProbeWatchTests.cpp tests/core/DiskWatchTests.cpp
    tests/core/ResourceManagerTests.cpp tests/core/CrashReportTests.cpp tests/core/CommandLineRedactTests.cpp
    tests/core/CrashUploadTests.cpp tests/core/TelemetryTests.cpp tests/core/LoggingTests.cpp
    tests/core/PaceLogTests.cpp tests/core/HeapTests.cpp tests/core/FastCoresTests.cpp
    tests/core/ConsoleOwnerTests.cpp tests/core/ConsoleTests.cpp
    tests/core/LocFormatTests.cpp tests/core/LaunchArgsTests.cpp tests/core/CpuBudgetTests.cpp
    tests/core/ThreadPlacementTests.cpp
    tests/core/NetworkPanelScaleTests.cpp tests/core/PerformancePanelPlaceTests.cpp tests/core/BackgroundRuleTests.cpp tests/core/FirstUseSettingsTests.cpp
    tests/core/HitMarkOverlapsTests.cpp tests/core/BugReportTests.cpp tests/core/ListReadAheadTests.cpp
    tests/core/ThreadWorkTests.cpp tests/core/LogTextQueueTests.cpp tests/core/ToolSampleTests.cpp
    tests/core/ReplaySourceTests.cpp tests/core/MemoryRefusalTests.cpp
  READS tests/samples
  ON windows SOURCES tests/core/LoaderLiftWindowsTests.cpp tests/core/NtfsUpcaseWindowsTests.cpp BECAUSE
    "the lock of the loader, its priority and the letters that NTFS holds for the same are of Windows"
  ON others SOURCES src/moho/app/BugReport.cpp src/online/Zip.cpp src/update/Utf8Path.cpp src/scfa/gal/effects/ShaderWorkers.cpp src/moho/misc/ReplaySource.cpp
    src/moho/app/LauncherPaths.cpp src/moho/render/PerformancePanelPlace.cpp src/platform/NewFile.cpp src/platform/posix/NewFilePosix.cpp BECAUSE
    "on Windows the engine that is linked has the bug report and the opening of replays, which are parts of the client")

# A first use is over once another test had it: these start a program of their own.
scfa_test_again(core_first_log_name OF core LABEL Core
  BREAKS "two threads that log at the start write the diagnostics into a file with half a name"
  ARGUMENTS --gtest_filter=FirstUseSettings.EveryThreadGetsTheWholeDiagnosticsLogName)

scfa_test_again(core_first_wait_handles OF core LABEL Core
  BREAKS "two threads that start to wait for files at once wait for different ones, and one hangs"
  ARGUMENTS --gtest_filter=FirstUseSettings.EveryThreadGetsTheSameWaitHandleSet)

scfa_test_again(core_first_report_name OF core LABEL Core
  BREAKS "a thread that asks for the newest crash report during the first use gets half its name, or none"
  ARGUMENTS --gtest_filter=FirstUseSettings.EveryThreadGetsTheWholeNewestReportName)

scfa_test(frame_sampler LABEL Core ENGINE client
  BREAKS "the sampler that explains a slow frame shows nothing, or stops the game"
  SOURCES tests/diagnostics/FrameSamplerTests.cpp
  ENVIRONMENT SCFA_FRAME_SAMPLER=set:10
    "SCFA_FRAME_SAMPLER_DUMP=set:${PROJECT_BINARY_DIR}/frame_sampler"
  ONLY windows client BECAUSE "the sampler reads the stacks of threads as only Windows gives them")
scfa_test_again(frame_sampler_switch OF frame_sampler LABEL Core
  BREAKS "the sampler cannot be switched on and off in a running game"
  ARGUMENTS --gtest_filter=FrameSamplerSwitch.*)

scfa_test(containers PROGRAM scfa_container_tests LABEL Containers ENGINE simulation
  BREAKS "a container of the engine loses, repeats or reorders its elements"
  SOURCES tests/containers/AStarOpenHeapTests.cpp tests/containers/SortedVectorMapTests.cpp tests/containers/FlowFieldGridTests.cpp
    tests/containers/ScfaContainerTests.cpp tests/containers/ScfaFastVectorTests.cpp
    tests/containers/ScfaStringTests.cpp tests/containers/LegacyAlgorithmTests.cpp
    tests/containers/LegacyDequeTests.cpp tests/containers/LegacyHashMapTests.cpp tests/containers/LegacyListTests.cpp
    tests/containers/LegacyStringTests.cpp tests/containers/LegacyTreeTests.cpp tests/containers/LegacyThreadTests.cpp
    tests/containers/LegacyVectorTests.cpp tests/containers/ThreadSlotTests.cpp)

scfa_test(lua LABEL Lua ENGINE simulation
  BREAKS "a script of the game or its interface behaves in another way than in the original's Lua"
  READS data docs/playing/KEYBOARD.md tests/lua/faf-keymap
  SOURCES tests/lua/LuaTestSupport.cpp tests/lua/LuaTailDispatchTests.cpp tests/lua/LuaScriptWatchTests.cpp tests/lua/LuaScriptReadOnceTests.cpp tests/lua/LuaPrefetchSetTests.cpp tests/lua/LuaLobbyWeatherTests.cpp tests/lua/LuaLauncherRoomTests.cpp tests/lua/LuaLauncherGameFiltersTests.cpp tests/lua/LuaLauncherGameCountTests.cpp tests/lua/LuaFastBuiltinsTests.cpp tests/lua/LuaEmptyMethodTests.cpp tests/lua/LuaChromeTests.cpp tests/lua/LuaBenchmarkTests.cpp tests/lua/LuaBadArgumentTests.cpp tests/lua/LuaArenaBufferTests.cpp tests/lua/LuaAndroidLanguageTests.cpp tests/lua/LuaLanguageTests.cpp tests/lua/LuaMetatableTests.cpp
    tests/lua/LuaOrdersHookTests.cpp tests/lua/LuaConstructionHookTests.cpp tests/lua/LuaSpecialGridTests.cpp
    tests/lua/LuaParserTests.cpp tests/lua/LuaBaseLibTests.cpp tests/lua/LuaStringLibTests.cpp
    tests/lua/LuaTableLibTests.cpp tests/lua/LuaMathLibTests.cpp tests/lua/LuaDebugLibTests.cpp
    tests/lua/LuaObjectApiTests.cpp tests/lua/LuaSaveDialogTests.cpp tests/lua/LuaChatSettingsTests.cpp
    tests/lua/LuaMissionLogTests.cpp tests/lua/LuaNotifyTests.cpp tests/lua/LuaLoadingScreenTests.cpp
    tests/lua/LuaGlassLevelTests.cpp tests/lua/LuaHotbuildSetsTests.cpp tests/lua/LuaPanelMotionTests.cpp
    tests/lua/LuaBattleWindowsTests.cpp tests/lua/LuaWindowMotionTests.cpp tests/lua/LuaSerializeTests.cpp
    tests/lua/LuaKeyframeTests.cpp tests/lua/LuaGcTests.cpp tests/lua/LuaGcIncrementalTests.cpp
    tests/lua/LuaLauncherIconsTests.cpp tests/lua/LuaLauncherLangTests.cpp tests/lua/LuaCrashDumpTests.cpp
    tests/lua/LuaLauncherUpdatesTests.cpp tests/lua/LuaLauncherWidgetsTests.cpp tests/lua/LuaCountryTipTests.cpp
    tests/lua/LuaLauncherGeneratedMapTests.cpp tests/lua/LuaLauncherHostTests.cpp
    tests/lua/LuaLauncherDownloadsTests.cpp tests/lua/LuaLauncherReplaysTests.cpp
    tests/lua/LuaLauncherServersTests.cpp tests/lua/LuaLauncherSoftwareRendererTests.cpp
    tests/lua/LuaLauncherPreloadTests.cpp tests/lua/LuaLauncherProfileFileTests.cpp
    tests/lua/LuaLauncherNotifyTests.cpp tests/lua/LuaLauncherHostedMenuTests.cpp
    tests/lua/LuaLauncherOptionsLogTests.cpp tests/lua/LuaLauncherGameSortTests.cpp
    tests/lua/LuaLauncherObserveTests.cpp tests/lua/LuaUiKitTests.cpp tests/lua/LuaUiScaleTests.cpp
    tests/lua/LuaServerFocusNoticeTests.cpp tests/lua/LuaMassFabsTests.cpp tests/lua/LuaWindowedMenuTests.cpp tests/lua/LuaScreenModeTests.cpp
    tests/lua/LuaLauncherModsTests.cpp tests/lua/LuaLobbyRoomTests.cpp tests/lua/LuaRoomAlertsTests.cpp
    tests/lua/LuaLobbyGlassTests.cpp tests/lua/LuaLobbyEntryTests.cpp tests/lua/LuaLobbySeatTests.cpp
    tests/lua/LuaLobbyKickTests.cpp tests/lua/LuaLobbyReloadTests.cpp tests/lua/LuaOptionNamesTests.cpp tests/lua/LuaOptionsAdvancedTests.cpp
    tests/lua/LuaOptionsDeviceClassTests.cpp tests/lua/LuaPrefsMoveTests.cpp tests/lua/LuaRoomLinkReconnectTests.cpp
    tests/lua/LuaLobbyOrderCheckTests.cpp tests/lua/LuaLobbyWindowedTests.cpp tests/lua/LuaBuildModeHookTests.cpp
    tests/lua/LuaNanSignTests.cpp tests/lua/LuaGriffHudTests.cpp tests/lua/LuaGriffCameraTests.cpp
    tests/lua/LuaGriffDraftTests.cpp tests/lua/LuaGriffKeysTests.cpp tests/lua/LuaTouchTipsTests.cpp
    tests/lua/LuaSmallKeyboardTests.cpp
    tests/lua/LuaChatPlaceTests.cpp tests/lua/LuaGamePanelsTests.cpp tests/lua/LuaReplayEventsTests.cpp tests/lua/LuaLobbyPingTests.cpp
    tests/lua/LuaLobbyEscTests.cpp tests/lua/LuaLobbyIceDebugTests.cpp tests/lua/LuaLobbySeatOrderTests.cpp
    tests/lua/LuaLobbyInvitationsTests.cpp tests/lua/LuaLobbyConnectionTestTests.cpp
    tests/lua/LuaLobbyInstantAssistTests.cpp tests/lua/LuaLobbyCarriedPlayersTests.cpp
    tests/lua/LuaLobbyServerModsTests.cpp tests/lua/LuaMarkerPlateTests.cpp tests/lua/LuaSignsTests.cpp
    tests/lua/LuaLobbyMapTests.cpp tests/lua/LuaLauncherJoinModsTests.cpp tests/lua/LuaLauncherPeopleTests.cpp tests/lua/LuaEscQuitTests.cpp
    tests/lua/LuaCampaignBriefingTests.cpp tests/lua/LuaCampaignTests.cpp tests/lua/LuaCoopHostTests.cpp
    tests/lua/LuaAiTargetTests.cpp tests/lua/LuaLanguageOptionTests.cpp tests/lua/LuaRegistryTests.cpp
    tests/lua/LuaRestrictionsTests.cpp tests/lua/LuaGcThreadsTests.cpp tests/lua/LuaLauncherBugReportTests.cpp
    tests/lua/LuaLobbyHandicapTests.cpp tests/lua/LuaLobbySpectatorDelayTests.cpp
    tests/lua/LuaKeyBindingsTests.cpp tests/lua/LuaKeysPageTests.cpp tests/lua/LuaLauncherFriendsTests.cpp
    tests/lua/LuaLobbyLanFilesTests.cpp tests/lua/LuaLanModTests.cpp
    tests/lua/LuaScoreHookTests.cpp tests/lua/LuaRendererOptionTests.cpp
    tests/lua/LuaClientArmiesTests.cpp tests/lua/LuaGcUpdateTests.cpp
    tests/lua/LuaLauncherPhonePageTests.cpp tests/lua/LuaGlassDialogTests.cpp
    tests/lua/LuaLateClickTests.cpp tests/lua/LuaAutolobbyCarriedPlayersTests.cpp
    tests/lua/LuaFrameCounterTests.cpp tests/lua/LuaGlobalCacheTests.cpp tests/lua/LuaHudPlacesTests.cpp
    tests/lua/LuaJoinedOpsTests.cpp tests/lua/LuaLauncherReturnMatchTests.cpp tests/lua/LuaLeaveLoadTests.cpp
    tests/lua/LuaLobbyRestoreTests.cpp tests/lua/LuaMapMarksTests.cpp tests/lua/LuaMatchResultTests.cpp
    tests/lua/LuaMemoryRefusalTests.cpp tests/lua/LuaNameRecordsTests.cpp tests/lua/LuaProfileTests.cpp
    tests/lua/LuaQuickCategoriesTests.cpp tests/lua/LuaQuickTablesTests.cpp tests/lua/LuaScriptEndTests.cpp
    tests/lua/LuaSelectionHookTests.cpp tests/lua/LuaServerGameLostTests.cpp tests/lua/LuaShortWaysTests.cpp
    tests/lua/LuaSkyWindowTests.cpp tests/lua/LuaTableSortKeysTests.cpp tests/lua/LuaTableSortTests.cpp
    tests/lua/LuaWaitingTests.cpp tests/lua/LuaWatchedBattleChatTests.cpp tests/lua/LuaWindowLookTests.cpp
  ARGUMENTS "--gtest_filter=-LuaGcThreads.*:LuaGcUpdate.*:LuaGcDroppedCoroutines.*"
  ON windows SOURCES tests/lua/ScrDebugHooksTests.cpp tests/lua/ScrMauiItemListTests.cpp
    tests/lua/ScrMauiBitmapTests.cpp tests/lua/ScrImportTests.cpp tests/lua/ScrMauiMovieTests.cpp
    tests/lua/ScrFromLuaTests.cpp tests/lua/ScrTextureDimensionsTests.cpp tests/lua/ScrSelectUnitsTests.cpp
    tests/lua/LanPackTests.cpp BECAUSE
    "they call functions of the client"
  ON windows SOURCES tests/lua/LuaLobbyPatchNotesTests.cpp BECAUSE "the Windows client supplies the profile dependencies"
  ON others SOURCES tests/lua/LuaLobbyPatchNotesTests.cpp src/moho/app/ProfileFile.cpp src/online/Json.cpp
    src/moho/app/LanModInfo.cpp src/online/ModInfo.cpp
    src/moho/app/ModFolder.cpp src/moho/app/LauncherPaths.cpp src/update/Utf8Path.cpp src/moho/ui/TouchHandlers.cpp
    src/moho/ui/UiVecSvg.cpp BECAUSE "they need these files of the client, which the simulation has not")

# The sim's worker threads and the collector's bit arrays stay once a thread collected as the sim's: a program of its own.
scfa_test_again(lua_gc_threads OF lua LABEL Lua
  BREAKS "the simulation's garbage collector checks a collection of the interface as if it were its own"
  ARGUMENTS --gtest_filter=LuaGcThreads.*)

scfa_test_again(lua_gc OF lua LABEL Lua PARTS 5
  BREAKS "an incremental collection loses references or a function loses the locals of a dropped coroutine"
  ARGUMENTS "--gtest_filter=LuaGcUpdate.*:LuaGcDroppedCoroutines.*")

scfa_test(reflection LABEL Reflection ENGINE simulation
  BREAKS "a saved game or a script value is read as another type"
  SOURCES tests/reflection/ReflectionTestSupport.cpp tests/reflection/RegistryTests.cpp tests/reflection/RefTests.cpp
    tests/reflection/PointerTypeTests.cpp tests/reflection/SavedGameTests.cpp)

scfa_test(startup LABEL Startup ENGINE simulation
  BREAKS "the game takes a path, a map or an option of its command line wrongly and does not start as asked"
  SOURCES tests/startup/StartupPathTests.cpp tests/startup/EnvNamesTests.cpp
    tests/startup/FloatingPointAtStartTests.cpp
  ON windows SOURCES tests/startup/StartupArgsTests.cpp BECAUSE "the words of the process come from its C library")

scfa_test(simulate_in_game LABEL Startup ENGINE client
  BREAKS "the carried player cannot start the live lockstep simulation on the game's threads"
  SOURCES tests/startup/SimulateInGameTests.cpp src/headless/LiveOptions.cpp
  DEFINES SCFA_HEADLESS_LIVE=1
  ONLY windows linux macos client BECAUSE "Android does not offer live simulation for carried players")

scfa_test(initializers_in_link_order LABEL Startup ENGINE none
  BREAKS "a system registers the engine's types and Lua functions in another order, and its games desync from the others"
  SOURCES tests/startup/initializers-in-link-order/FileA.cpp tests/startup/initializers-in-link-order/FileB.cpp
    tests/startup/initializers-in-link-order/FileC.cpp
    tests/startup/initializers-in-link-order/InitializersInLinkOrderTests.cpp)

scfa_test(lua_coroutine PROGRAM scfa_coroutine_tests LABEL Existing ENGINE simulation
  BREAKS "a script that waits is woken wrongly or never"
  SOURCES tests/lua/CoroutineTests.cpp)

scfa_test(damage_callback_stack LABEL Sim ENGINE simulation
  BREAKS "a script that is called when a unit is hit spoils the stack, and the game crashes later"
  SOURCES tests/lua/DamageCallbackStackTests.cpp)

scfa_test(fatal_signals LABEL Core ENGINE none
  BREAKS "a test without the engine crashes, and nothing says in which function"
  SOURCES tests/platform/FatalSignalTests.cpp)

scfa_test(linux_toolchain PROGRAM scfa-linux-toolchain-check LABEL Core ENGINE none
  BREAKS "the compiler or its library was set up so that floating point, threads or exceptions behave otherwise"
  SOURCES tests/linux/ToolchainCheck.cpp
  EACH_BUILD "Checking what the compiler was set up for"
  ONLY others BECAUSE "it checks the toolchains of these systems")

scfa_test(win32_shim_handles PROGRAM scfa_win32_shim_tests LABEL Core ENGINE simulation
  BREAKS "the files, handles or folders of the shared code behave in another way than on Windows"
  SOURCES tests/linux/Win32ShimHandleTests.cpp tests/linux/Win32ShimFolderTests.cpp
    tests/linux/Win32ShimFileOperationTests.cpp tests/linux/Win32ShimTimeTests.cpp
    tests/linux/Win32ShimAffinityTests.cpp tests/linux/VfsMixedCaseTests.cpp tests/linux/VfsZipNameRaceTests.cpp
    tests/linux/LauncherPathsTests.cpp src/moho/app/LauncherPaths.cpp src/update/Utf8Path.cpp
  ONLY others BECAUSE "it is the stand-in for Windows")

scfa_test(macos_worker_pool_cpu_queries PROGRAM scfa_macos_worker_pool_tests LABEL Sim ENGINE simulation
  BREAKS "on a Mac each piece of work asks the system for the number of processors, and frames get slow"
  SOURCES tests/macos/WorkerPoolCpuQueryTests.cpp src/moho/app/UserWorkerPool.cpp
  ARGUMENTS --gtest_filter=-MacOsWorkerPool.WithTheCacheOff*:MacOsWorkerPool.AMatchsLaunchArgumentsLeaveTheCacheOn
  ONLY macos BECAUSE "the kernel of macOS alone is asked for the number of processors")

scfa_test(library_memory LABEL Core ENGINE simulation
  BREAKS "memory of the C++ library is freed by the engine's own allocator, and the program crashes"
  SOURCES tests/core/LibraryMemoryTests.cpp
  ONLY others BECAUSE "on Windows the engine and the C++ library take memory from one place")

scfa_test(launcher_files LABEL Core ENGINE simulation
  BREAKS "the launcher looks for the game or its maps in a wrong folder, or an update of FAF's files goes astray"
  EACH_RUN "it starts another program"
  SOURCES tests/online/LauncherPathTextTests.cpp tests/online/GameFilesUpdateTests.cpp src/update/Utf8Path.cpp
  ON others SOURCES src/moho/app/LauncherPaths.cpp BECAUSE "on Windows the engine that is linked has the launcher's paths")

scfa_test(glibc_hypot LABEL Platform ENGINE none
  BREAKS "a build for an older Linux asks its C library for a function that is not there, and does not start"
  SOURCES tests/linux/GlibcHypotTests.cpp src/platform/posix/GlibcHypot.cpp
  ONLY linux client BECAUSE "only the C library of Linux has versions of a function")

scfa_test(lock_order LABEL Platform ENGINE simulation
  BREAKS "two threads that take two locks in another order each hang the game, and no build for races tells it"
  SOURCES tests/platform/LockOrderTests.cpp
  ONLY races)

scfa_test_module(scfa_planted_order FOR "has two globals that are made in the wrong order, for the test memory_faults"
  SOURCES tests/platform/PlantedOrderFirst.cpp tests/platform/PlantedOrderSecond.cpp)

scfa_test(memory_faults LABEL Platform ENGINE none
  BREAKS "`scfa test memory` passes over a fault that it promises to find, and nobody hears of it"
  SOURCES tests/platform/PlantedFaultTests.cpp
  ONLY memory
  ON linux NEEDS scfa_planted_order BECAUSE "AddressSanitizer looks at the order of globals on Linux alone")
scfa_test_file(memory_faults FILE tests/platform/PlantedFaultTests.cpp DEFINES SCFA_HAS_PLANTED_ORDER=1)
scfa_test_path(memory_faults planted-order "$<TARGET_FILE:scfa_planted_order>")

scfa_test(race_faults LABEL Platform ENGINE none
  BREAKS "`scfa test races` passes over a race, and nobody hears of it"
  SOURCES tests/platform/PlantedFaultTests.cpp
  ONLY races)

scfa_test(x87_block LABEL Existing ENGINE none
  BREAKS "a value of the 32-bit engine stays on the x87 stack, and later results are wrong"
  SOURCES tests/sim_math/X87BlockTests.cpp src/legacy/math/X87Math.cpp src/legacy/math/Libm.cpp
    tests/sim_math/KnownAnswerTests.cpp tests/sim_math/StoredStepsTests.cpp
  ONLY x86)

scfa_test_again(reflection_alone.ReflectionRefAdapters.NullObjectsKeepTheDeclaredType
  OF reflection LABEL Reflection
  BREAKS "the adapters of null objects work only when another test ran before"
  ARGUMENTS --gtest_filter=ReflectionRefAdapters.NullObjectsKeepTheDeclaredType)

scfa_test_again(reflection_alone.ReflectionRegistry.OldBoostPointerNamesBecomeTheCurrentOnes
  OF reflection LABEL Reflection
  BREAKS "names of old saves are known only when another test ran before"
  ARGUMENTS --gtest_filter=ReflectionRegistry.OldBoostPointerNamesBecomeTheCurrentOnes)

scfa_test_again(reflection_alone.ReflectionRegistry.UnknownAndNullNamesFindNothing
  OF reflection LABEL Reflection
  BREAKS "an unknown name is refused only when another test ran before"
  ARGUMENTS --gtest_filter=ReflectionRegistry.UnknownAndNullNamesFindNothing)

scfa_test_again(macos_worker_pool_cpu_queries_uncached OF macos_worker_pool_cpu_queries LABEL Sim
  BREAKS "the switch for this memory, which is read once in a process, does nothing"
  ARGUMENTS /nocpucountcache --gtest_filter=MacOsWorkerPool.WithTheCacheOff*)

scfa_test_again(macos_worker_pool_cpu_queries_launch_args OF macos_worker_pool_cpu_queries LABEL Sim
  BREAKS "the words with which a game is started switch this memory off"
  ARGUMENTS --gtest_filter=MacOsWorkerPool.AMatchsLaunchArgumentsLeaveTheCacheOn)

scfa_test(large_pages PROGRAM scfa_large_page_tests LABEL Core ENGINE simulation
  BREAKS "on Linux the game stands still for some milliseconds while the system makes room for a large page of memory"
  SOURCES tests/memory/LargePageAdviceTests.cpp tests/memory/LargePageRegionTests.cpp)
