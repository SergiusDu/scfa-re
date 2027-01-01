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
# The same file is the target's script (cmake -P), which assembles the app in a fresh folder and then replaces the
# old one, so a failed step leaves the previous app as it was.

include("${CMAKE_CURRENT_LIST_DIR}/../base/files/glob.cmake")
if(CMAKE_SCRIPT_MODE_FILE)
  include("${CMAKE_CURRENT_LIST_DIR}/assemble-macos-app.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
  return()
endif()

# --- Configure mode -----------------------------------------------------------------------------------------------
set(SCFA_MACOS_APP_NAME "Forged Alliance (scfa-re)" CACHE STRING "The macOS app's name, without .app")
string(TOLOWER "${SCFA_MACOS_APP_NAME}" _scfa_macos_app_name) # most Mac disks take both cases for one name
if(_scfa_macos_app_name STREQUAL "scfa_client")
  message(FATAL_ERROR "SCFA_MACOS_APP_NAME: scfa_client.app is the client's own bundle in the build folder")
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
add_custom_target(scfa_macos_app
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
    -P "${CMAKE_CURRENT_LIST_FILE}"
  COMMENT "Making ${SCFA_MACOS_APP_NAME}.app"
  WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}" VERBATIM)
add_dependencies(scfa_macos_app scfa_client scfa_re_setup)
if(SCFA_MACOS_APP_SERVER)
  add_dependencies(scfa_macos_app server)
endif()
set_target_properties(scfa_macos_app PROPERTIES FOLDER "Package")
