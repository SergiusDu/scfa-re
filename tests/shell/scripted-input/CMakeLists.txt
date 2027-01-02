# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Builds the game input fixtures, the dummy SDL capture adapter and the receiver of the quit event of macOS.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${PROJECT_SOURCE_DIR}/src/platform/sdl/scripted-input/scripted-input-sources.cmake")
function(scfa_add_scripted_input_fixture)
  scfa_scripted_input_sources(sources FROM_CHECKOUT)
  list(TRANSFORM sources PREPEND "${PROJECT_SOURCE_DIR}/")
  scfa_target(scfa_scripted_input_tests KIND EXECUTABLE EXCLUDE_FROM_ALL FOR "checks delivery of the game's scripted input" SOURCES
    TestInputQueueTests.cpp TestInputScriptTests.cpp TestInputTargetsTests.cpp
    TestInputKeyboardTests.cpp TestInputPointerTests.cpp TestInputDialogsTests.cpp
    "${PROJECT_SOURCE_DIR}/tests/shell/TouchTimersTests.cpp"
    ${sources})
  target_include_directories(scfa_scripted_input_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
  if(WIN32)
    target_compile_definitions(scfa_scripted_input_tests PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
  else()
    target_include_directories(scfa_scripted_input_tests PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/posix/win32")
  endif()
  if(MSVC)
    target_compile_options(scfa_scripted_input_tests PRIVATE /EHsc /FIplatform/PlatformDefines.h /FIWindows.h)
  else()
    target_compile_options(scfa_scripted_input_tests PRIVATE "SHELL:-include platform/PlatformDefines.h -include windows.h")
  endif()
  target_compile_definitions(scfa_scripted_input_tests PRIVATE SDL_MAIN_HANDLED)

  scfa_target(scfa_dummy_mouse_capture KIND OBJECT EXCLUDE_FROM_ALL FOR "stands in for SDL mouse capture in the tests" SOURCES DummyMouseCapture.cpp)
  # The SCFA_SDL_Replace* entry points stand in SDL by our patch; no header of SDL's inside is included here.
  target_link_libraries(scfa_dummy_mouse_capture PRIVATE scfa_codegen SDL3::SDL3-static)
  set_target_properties(scfa_dummy_mouse_capture PROPERTIES FOLDER "Tests/Shell")

  target_link_libraries(scfa_scripted_input_tests PRIVATE scfa_codegen scfa_scripted_mouse_source SDL3::SDL3-static gtest_main)
  # The test compiles the real script producers. Give both them and the driver adapter the project's own settings.
  scfa_ours(scfa_scripted_input_tests scfa_dummy_mouse_capture)
  set_target_properties(scfa_scripted_input_tests PROPERTIES FOLDER "Tests/Shell")
  scfa_test_binary(scripted_input PROGRAM scfa_scripted_input_tests LABEL Shell
    BREAKS "a scripted pointer action reaches the wrong game window or never arrives")
endfunction()

# The receiver of the quit event of macOS, one for both tests that use it. On its own, as the BOOL of Apple is another type
# than that of the POSIX <windows.h>, which the files of the client get before all others.
function(scfa_add_mac_quit_application)
  scfa_target(scfa_mac_quit_application KIND OBJECT EXCLUDE_FROM_ALL FOR "stands in for the application of Cocoa in the tests" SOURCES
    "${PROJECT_SOURCE_DIR}/tests/shell/MacQuitApplication.cpp")
  target_include_directories(scfa_mac_quit_application PRIVATE "${PROJECT_SOURCE_DIR}/src")
  target_link_libraries(scfa_mac_quit_application PRIVATE scfa_codegen scfa_mac_quit)
  set_target_properties(scfa_mac_quit_application PROPERTIES FOLDER "Tests/Shell")
  scfa_ours(scfa_mac_quit_application)
endfunction()

scfa_add_scripted_input_fixture()
if(SCFA_PLATFORM_MACOS)
  scfa_add_mac_quit_application()
endif()
