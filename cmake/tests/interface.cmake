# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The tests of the interface, the window, input and sound: one row for each program, read on every system.
# cmake/base/marks/test.cmake says what the words mean.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests

scfa_test(touch_controls PROGRAM scfa_touch_tests LABEL Touch ENGINE none
  BREAKS "a gesture on the touch screen orders something else than the player meant"
  SOURCES tests/touch/TouchInputTests.cpp tests/touch/GriffAttackTests.cpp tests/touch/TouchStrokeTests.cpp tests/touch/TouchRailTests.cpp
    tests/touch/TouchDraftTests.cpp tests/touch/TouchUndoTests.cpp tests/touch/TouchGriffHandleTests.cpp
    tests/touch/TouchCoversTests.cpp tests/touch/TouchPageInputTests.cpp tests/touch/TapTargetTests.cpp
    tests/touch/ListDragTests.cpp tests/touch/GriffDraftTests.cpp tests/touch/GriffUndoTests.cpp
    tests/touch/GriffLassoTests.cpp tests/touch/GriffEdgeTests.cpp tests/touch/GriffGroupsTests.cpp
    tests/touch/GriffPlaceTests.cpp tests/touch/GriffTapTests.cpp tests/touch/GriffCameraTests.cpp
    tests/touch/GriffCrowdTests.cpp tests/touch/GriffSkirtsTests.cpp tests/touch/GriffCameraClearTests.cpp
    tests/touch/HostQueueTests.cpp tests/touch/ScreenSizeTests.cpp tests/touch/HeldTipTests.cpp
    src/platform/touch/TouchInput.cpp src/platform/touch/Stroke.cpp src/platform/touch/Rail.cpp
    src/platform/touch/Draft.cpp src/platform/touch/PageInput.cpp)

scfa_test(ui_layout_solver PROGRAM scfa_ui_layout_tests LABEL Ui ENGINE none
  BREAKS "a window of the interface has its parts in wrong places or sizes"
  SOURCES tests/ui/UiLayoutSolverTests.cpp src/moho/ui/UiLayoutSolver.cpp)

scfa_test(audio_cue_recovery PROGRAM scfa_audio_tests LABEL Audio ENGINE client
  BREAKS "a sound goes missing after the player plugs in headphones"
  SOURCES tests/audio/AudioCueRecoveryTests.cpp tests/audio/DistantSoundsTests.cpp tests/audio/MissingVoicesTests.cpp
    tests/audio/GameOverFadeTests.cpp
  ONLY client)

scfa_test(shell_mouse LABEL Shell ENGINE client
  BREAKS "the mouse wheel zooms at another place than the pointer"
  SOURCES tests/shell/ShellMouseEventTests.cpp tests/shell/ShellInputTests.cpp tests/shell/ShellQuitTests.cpp
    tests/shell/WindowScriptTests.cpp tests/shell/scripted-input/ToolModifierReleaseTests.cpp
  LIBRARIES scfa_dummy_mouse_capture
  ONLY client)

scfa_test(display_rules PROGRAM scfa_display_rule_tests LABEL Shell ENGINE none
  BREAKS "the game starts in a window that no screen can show, or draws a frame of another size than its window wants"
  SOURCES tests/app/WindowSizeTests.cpp tests/view/ScreenSpacesTests.cpp src/scfa/view/ScreenSpaces.cpp
    tests/view/DisplayKindTests.cpp tests/view/ResolveScreenTests.cpp tests/platform/DisplayFactsTests.cpp
    src/platform/Edid.cpp src/platform/linux/DrmConnectors.cpp src/scfa/view/DisplayKind.cpp
    src/scfa/view/ResolveScreen.cpp)

scfa_test(quit_request LABEL Shell ENGINE none
  BREAKS "the game closes without asking, or asks when the computer shuts down and holds it up"
  SOURCES tests/shell/QuitRequestTests.cpp
    tests/shell/WaitingEventsTests.cpp)

# On SDL's stand-in for a screen: no window appears.
scfa_test(quit_queue LABEL Shell ENGINE client
  BREAKS "a player's wish to quit does not arrive in the game, or a Linux desktop shows its window without the icon"
  SOURCES tests/shell/QuitQueueTests.cpp tests/shell/RelativeMouseReleaseTests.cpp tests/shell/PlayerLeftTests.cpp tests/shell/DesktopAppIdTests.cpp tests/shell/WindowScriptTests.cpp
    tests/shell/scripted-input/ToolModifierReleaseTests.cpp
  LIBRARIES scfa_dummy_mouse_capture
  ONLY others client BECAUSE "the window of SDL is not the one of Windows"
  ON macos LIBRARIES scfa_mac_quit scfa_mac_quit_application BECAUSE "Cocoa delivers the quit event")

# Apple's events and stand-ins for screens inside the process: no window and no application object.
scfa_test(mac_quit LABEL Shell ENGINE none
  BREAKS "on macOS the game holds up a logout with a question, or draws at 60 on a display of 120 Hz"
  SOURCES tests/shell/MacQuitTests.cpp tests/shell/MacRefreshRateTests.cpp tests/shell/MacDisplayFactsTests.cpp
  LIBRARIES scfa_mac_quit scfa_mac_quit_application
  ONLY macos client BECAUSE "only macOS asks an app to quit by an event, and names another rate than the real one")

# The built bundle, and a full screen that covers the display, on SDL's stand-in for it: no window appears.
scfa_test(mac_game_mode LABEL Shell ENGINE client
  BREAKS "macOS does not turn on Game Mode, and other programs take processor and graphics card from the game"
  SOURCES tests/shell/MacGameModeTests.cpp
  LIBRARIES "$<LINK_LIBRARY:FRAMEWORK,CoreFoundation>"
  NEEDS scfa_client
  ONLY macos client BECAUSE "Game Mode is of macOS")
scfa_test_path(mac_game_mode client-bundle "${PROJECT_BINARY_DIR}/scfa_client.app")
scfa_test_path(mac_game_mode client-program "$<TARGET_FILE:scfa_client>")

# It skips unless SCFA_KEYS_NEEDED is set, as in the workflow: the keys go to whatever window is in front.
scfa_test(keyboard_read LABEL Shell ENGINE none
  BREAKS "a key counts as held that is not, or the other way round"
  SOURCES tests/platform/KeyboardReadTests.cpp
  LIBRARIES user32
  ONLY windows BECAUSE "the keyboard is read by calls of Windows")

scfa_test(fullscreen_window LABEL Shell ENGINE client
  BREAKS "the game loses or keeps the screen when it goes to full screen and back"
  SOURCES tests/shell/FullscreenWindowTests.cpp tests/shell/CrashMessageTests.cpp
  ONLY windows client BECAUSE "the hidden desktop and the calls that it replaces are of Windows")

scfa_test(mouse_button_state LABEL Shell ENGINE none
  BREAKS "a button counts as held after it was let go, and the interface drags along"
  SOURCES tests/shell/MouseButtonStateTests.cpp
  LIBRARIES SDL3::Headers
  ONLY client)

scfa_test(exit_with_parent LABEL Shell ENGINE simulation
  BREAKS "an auxiliary game process outlives its parent"
  SOURCES tests/linux/ExitWithParentTests.cpp
  ONLY linux macos BECAUSE "the POSIX client uses a watched child and the test exercises its POSIX implementation")

scfa_test(display LABEL Shell ENGINE none
  BREAKS "the game picks a size or a mode of the screen that nobody chose"
  READS src
  SOURCES tests/shell/DefaultSizeTests.cpp tests/shell/WindowPlaceTests.cpp tests/shell/RendererChoiceTests.cpp
    tests/platform/DisplayModeRuleTests.cpp tests/platform/DisplayModesTests.cpp)

scfa_test(typing_keys LABEL Shell ENGINE none
  BREAKS "a key on a localized keyboard does not reach the game"
  SOURCES tests/shell/TypingKeysTests.cpp
  LIBRARIES SDL3::Headers
  ONLY client)

scfa_test(ui_art LABEL UI ENGINE none
  BREAKS "a picture of the interface is missing or drawn wrongly"
  SOURCES tests/ui/UiArtTests.cpp src/moho/ui/UiArt.cpp src/moho/ui/UiArtSvg.cpp
  LIBRARIES scfa_lunasvg scfa_zlib
  ONLY client)

scfa_test(ui_shape LABEL UI ENGINE none
  BREAKS "panels, bars and rings of the interface have wrong edges, colours or movement"
  SOURCES tests/ui/UiShapeTests.cpp tests/ui/UiVecPackTests.cpp tests/ui/UiVecSvgTests.cpp
    tests/ui/UiRasterCacheTests.cpp tests/ui/UiBusyTests.cpp tests/ui/UiTexturePrefetchTests.cpp
    tests/ui/UnitBarsTests.cpp tests/ui/RangeFieldTests.cpp tests/ui/UiKeptBlocksTests.cpp
    tests/ui/UiFrameListTests.cpp tests/ui/UiQuietFramesTests.cpp tests/ui/UiPlacementTests.cpp
  ON others SOURCES src/moho/ui/UiShape.cpp src/moho/ui/UiVecPack.cpp src/moho/ui/UiVecSvg.cpp
    src/moho/ui/UiVecLuaPictures.cpp src/moho/ui/UiVecRaster.cpp src/moho/ui/UiRasterCache.cpp
    src/moho/ui/UiBusy.cpp src/moho/render/textures/UiTexturePrefetchList.cpp src/moho/render/RangeField.cpp
    src/moho/ui/UiKeptBlocks.cpp src/moho/ui/UiQuietFrames.cpp
    BECAUSE "without the engine it needs the files itself"
  ON windows client ENGINE client SOURCES tests/ui/SafeAreaTests.cpp tests/ui/DragPlacesTests.cpp
    tests/ui/TouchPlacesTests.cpp BECAUSE
    "they are parts of the client, which only this system's test programs link")

scfa_test(waypoint_followers LABEL UI ENGINE none
  BREAKS "the player drags the waypoint of a factory, and its engineers stay behind or others go along"
  SOURCES tests/ui/WaypointFollowersTests.cpp src/moho/ui/WaypointFollowers.cpp)

scfa_test(map_picture LABEL UI ENGINE none
  BREAKS "the picture of a map in the lobby is blurred, has wrong colours or shows what the map hides"
  SOURCES tests/ui/MapPictureTests.cpp src/moho/render/mappicture/MapPainter.cpp
    src/moho/render/mappicture/MapPictureFile.cpp src/moho/render/mappicture/MapPictureSharpen.cpp
    src/moho/render/mappicture/MapPictureWork.cpp src/scfa/gal/backends/common/BlockCompression.cpp
  INCLUDES "${SCFA_DEPENDENCIES_DIR}/DirectX-Headers/include/directx")

scfa_test(ui_cursor LABEL UI ENGINE client
  BREAKS "the shown cell under the pointer is not the one that a building would take, or a typed letter is lost"
  SOURCES tests/ui/CursorCellTests.cpp tests/ui/TypedLetterTests.cpp
    tests/ui/ListRowsTests.cpp
  ONLY client)

scfa_test(ui_capture LABEL UI ENGINE client
  BREAKS "after a window of the interface has gone, all clicks still go to it"
  SOURCES tests/ui/MouseCaptureTests.cpp
  ONLY client)

scfa_test(log_view_model LABEL UI ENGINE none
  BREAKS "the log window selects, wraps or groups other lines than it shows"
  SOURCES tests/app/LogViewModelTests.cpp)

scfa_test(ui_lua LABEL Ui ENGINE client
  BREAKS "a script of the interface that draws shapes or moves a window has no effect"
  SOURCES tests/ui/UiTransitionTests.cpp tests/ui/UiShapeLuaTests.cpp tests/ui/UiLazyVarTests.cpp
    tests/ui/UiDrawingsTests.cpp
  READS data/scfa/svg
  ONLY client)

scfa_test(ui_atlas LABEL Ui ENGINE client
  BREAKS "small pictures of the interface show parts of other pictures"
  SOURCES tests/ui/UiRgbaAtlasTests.cpp
  ONLY client)

# The performance panel: its numbers and words, the history behind its tab Network, its reading as JSON, and what a closed
# panel costs. The last one's tests stand counters in the place of PerformancePanel.cpp, which no test links.
scfa_test(performance_reading LABEL Render ENGINE none
  BREAKS "the performance panel shows a wrong number or word, or costs time while it is closed"
  SOURCES tests/render/PerformanceReadingTests.cpp tests/render/FrameTimesTests.cpp tests/render/FrameLimitTests.cpp tests/render/PerformanceNetworkTests.cpp
    tests/render/PerformanceHooksTests.cpp tests/render/PerformanceJsonTests.cpp tests/render/DisplayedFramesTests.cpp
    tests/render/PerformanceWordsTests.cpp tests/render/PerformancePlaceTests.cpp tests/render/TextCutTests.cpp
    src/moho/render/PerformanceWords.cpp src/moho/render/PerformanceReading.cpp src/moho/render/PerformanceNetwork.cpp src/moho/render/PerformanceJson.cpp
    src/netlink/Json.cpp src/platform/Processors.cpp
    tests/launch/CppTextTests.cpp
  READS docs/playing/PERFORMANCE_PANEL.md src
  ON windows SOURCES src/platform/windows/ProcessorsWindows.cpp BECAUSE "each system counts its processors by its own calls"
  ON macos SOURCES src/platform/macos/ProcessorsMacos.cpp BECAUSE "each system counts its processors by its own calls"
  ON linux android SOURCES src/platform/linux/ProcessorsLinux.cpp BECAUSE "Android has the kernel of Linux")

scfa_test(set_focus_raise LABEL Shell ENGINE simulation
  BREAKS "a developer's window jumps to the front, or does not come when asked"
  SOURCES tests/shell/SetFocusRaiseTests.cpp src/platform/posix/Win32WindowPosix.cpp
  ONLY others BECAUSE "it is the stand-in for the window calls of Windows")

scfa_test(script_sound_reap LABEL Audio ENGINE client
  BREAKS "sounds that have ended keep their places until no new one plays"
  SOURCES tests/audio/ScriptSoundReapTests.cpp
  ONLY client)

scfa_test(shell_tool_window_owner LABEL Shell ENGINE client
  BREAKS "a developer's window hides behind the game, or keeps the game's window from closing"
  SOURCES tests/shell/ToolWindowOwnerTests.cpp
  ONLY client)
