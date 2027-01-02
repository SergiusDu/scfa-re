include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Added in our engine implementation (macOS milestone, #272): the macOS app, "Forged Alliance (scfa-re).app", built
# on the Mac it runs on from a client build (SCFA_POSIX_CLIENT=ON), as docs/playing/MACOS.md describes:
#
#   cmake --preset macos-clang-arm64-release -DSCFA_POSIX_CLIENT=ON
#   cmake --build --preset macos-clang-arm64-release --target scfa_macos_app
#
# The app holds the client, its libraries (MoltenVK, DXC), the engine's own data (scfa/, scfa-lua.nx2, scfa-ui.nx2 when
# built), the server that hosts a game "On my PC", scfa-re-setup for FAF's game files, and its start script
# (tools/release/macos/launcher.sh) as the app's program: everything the engine looks for beside its program is in
# Contents/MacOS, the data as links to Contents/Resources. The icon is the project's logo (docs/images/logo.png); Info.plist carries the build's version
# (cmake/engine/build-info.cmake). The app is signed with SCFA_MACOS_SIGN_IDENTITY: "-" signs it for the Mac that built it
# only; a Developer ID identity also turns on the hardened runtime that notarization asks for (not tried yet, #272).
# tools/release/macos/build.sh builds it and copies it into Applications.
#
# assemble-macos-app.cmake is the target's script (cmake -P): it assembles the app in a fresh folder and then replaces the old
# one, so a failed step leaves the previous app as it was.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")

# Declares the app: its name and signing identity, and the target that assembles it. The root project calls it once
# the client, the server and the setup are there.
function(scfa_add_macos_app)
  set(SCFA_MACOS_APP_NAME "Forged Alliance (scfa-re)" CACHE STRING "The macOS app's name, without .app")
  string(TOLOWER "${SCFA_MACOS_APP_NAME}" _scfa_macos_app_name) # most Mac disks take both cases for one name
  if(_scfa_macos_app_name STREQUAL "scfa_client")
    scfa_fault(name-duplicate FOUND "SCFA_MACOS_APP_NAME: scfa_client.app is the client's own bundle in the build folder"
      NEEDED "a name of the app other than the client's bundle" NEXT "Give the app another name with -DSCFA_MACOS_APP_NAME")
  endif()
  set(SCFA_MACOS_SIGN_IDENTITY "-" CACHE STRING
      "codesign identity for the macOS app: \"-\" signs it for this Mac only; a Developer ID signs it for others")
  option(SCFA_MACOS_APP_SERVER "Put the server, which hosts a game On my PC, into the macOS app" ON)

  set(_scfa_macos_app "${PROJECT_BINARY_DIR}/${SCFA_MACOS_APP_NAME}.app")
  scfa_client_icon(_scfa_macos_app_icon)
  set(_scfa_macos_app_server "")
  if(SCFA_MACOS_APP_SERVER)
    set(_scfa_macos_app_server "$<TARGET_FILE:server>")
  endif()
  scfa_step_each_time(scfa_macos_app DOES "Making ${SCFA_MACOS_APP_NAME}.app"
    BECAUSE "macOS starts the game, the server and the setup as one app"
    EACH_TIME "it holds the folders with the engine's data and licences, and only a walk through both says what changed there"
    COMMAND "${CMAKE_COMMAND}"
      "-DAPP=${_scfa_macos_app}"
      "-DCLIENT=$<TARGET_FILE:scfa_client>"
      "-DDATA_DIR=${PROJECT_BINARY_DIR}" # the bundle of the client has only links to them
      "-DICON=${_scfa_macos_app_icon}"
      "-DSETUP=$<TARGET_FILE:scfa_re_setup>"
      "-DSERVER=${_scfa_macos_app_server}"
      "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
      "-DBUILD_INFO=${PROJECT_BINARY_DIR}/generated/faf/BuildInfoGenerated.h"
      "-DMIN_MACOS=${CMAKE_OSX_DEPLOYMENT_TARGET}"
      "-DIDENTITY=${SCFA_MACOS_SIGN_IDENTITY}"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/assemble-macos-app.cmake")
  add_dependencies(scfa_macos_app scfa_client scfa_re_setup)
  if(SCFA_MACOS_APP_SERVER)
    add_dependencies(scfa_macos_app server)
  endif()
  set_target_properties(scfa_macos_app PROPERTIES FOLDER "Package")
endfunction()
