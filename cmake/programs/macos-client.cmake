include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/925
#
# The game's client on macOS as an app bundle in the build folder, which Game Mode needs.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/target.cmake")

# Sets <out> to the file with the icon of both apps, this one and the packaged one (macos-app.cmake).
function(scfa_client_icon out)
  set(${out} "${PROJECT_BINARY_DIR}/generated/AppIcon.icns" PARENT_SCOPE)
endfunction()

# Makes scfa_client an app bundle.
function(scfa_make_client_bundle)
  # GUARDED(speed): on macOS the client is an app bundle, scfa_client.app, that declares itself a game.
  #   Why: macOS turns Game Mode (the CPU and the GPU for the game first) on only for a bundle whose Info.plist does;
  #     for a bare executable, one with an embedded Info.plist included, it stays off.
  #   Evidence: https://github.com/Draiget/scfa-re/blob/master/docs/playing/DISPLAY.md#game-mode-on-macos
  #   Guard: https://github.com/Draiget/scfa-re/blob/master/tests/shell/MacGameModeTests.cpp fails without the bundle,
  #     its keys or the links below.
  #   To change it: repeat that section's measurement, then update this block, the section and the test together.
  set(SCFA_APP_NAME "Forged Alliance")
  set(SCFA_APP_IDENTIFIER io.github.draiget.scfa-re.client) # another app than the packaged one, for macOS
  set(SCFA_APP_PROGRAM scfa_client)
  set(SCFA_APP_SHOWN 0.0.0) # macOS wants numbers; the game shows its version itself
  set(SCFA_APP_NUMBERS 0.0.0)
  set(SCFA_APP_MIN_MACOS "${CMAKE_OSX_DEPLOYMENT_TARGET}")
  set(form "${PROJECT_SOURCE_DIR}/tools/release/macos/Info.plist.in")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${form}")
  file(READ "${form}" text)
  string(CONFIGURE "${text}" text @ONLY)
  scfa_write("${PROJECT_BINARY_DIR}/generated/ClientInfo.plist" CONTENT "${text}" WHY "macOS reads from it that this is a game")
  # The Dock's picture, also without the packaged app: https://github.com/Draiget/scfa-re/issues/878
  scfa_client_icon(icon)
  set(logo "${PROJECT_SOURCE_DIR}/docs/images/logo.png")
  scfa_step(scfa_client_icon DOES "Making the client's icon" BECAUSE "the Dock shows it" IN "${logo}"
    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/macos-icon.cmake" OUT "${icon}"
    COMMAND "${CMAKE_COMMAND}" "-DLOGO=${logo}" "-DICON=${icon}"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/macos-icon.cmake")
  add_dependencies(scfa_client scfa_client_icon)
  target_sources(scfa_client PRIVATE "${icon}")
  set_source_files_properties("${icon}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
  set_target_properties(scfa_client PROPERTIES
    MACOSX_BUNDLE ON
    MACOSX_BUNDLE_INFO_PLIST "${PROJECT_BINARY_DIR}/generated/ClientInfo.plist")
  # The engine reads its files beside its program, in the bundle. They stay in the build folder, where the programs
  # built next to the client look for them too, and the bundle links to them. A link leads nowhere until its file is
  # there: scfa-ui.nx2 is optional, `server`, which the launcher starts to host a game, is a target of its own,
  # headless_live simulates carried players (cmake/programs/headless.cmake), and faf-uid is the player's. What the game writes
  # goes to the build folder too (platform/ProgramFolder.h).
  set(links "")
  foreach(file IN ITEMS scfa scfa-lua.nx2 scfa-ui.nx2 libMoltenVK.dylib libdxcompiler.dylib server headless_live faf-uid)
    list(APPEND links
      COMMAND "${CMAKE_COMMAND}" -E create_symlink "../../../${file}" "$<TARGET_FILE_DIR:scfa_client>/${file}")
  endforeach()
  # scfa_client in the build folder starts the program in the bundle, Game Mode included. It also takes the place of
  # the bare executable that an older build left there, which would go on starting the old version.
  scfa_step(scfa_client_links DOES "Linking the client's bundle and the build folder"
    BECAUSE "the engine looks for its files beside its program, and people start build/<form>/scfa_client" AFTER scfa_client
    ${links}
    COMMAND "${CMAKE_COMMAND}" -E create_symlink "scfa_client.app/Contents/MacOS/scfa_client"
            "${PROJECT_BINARY_DIR}/scfa_client")
endfunction()
