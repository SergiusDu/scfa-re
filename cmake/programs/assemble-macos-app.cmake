# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Assembles and signs the macOS app before the package target replaces the previous bundle.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

include("${CMAKE_CURRENT_LIST_DIR}/../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/glob.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/run.cmake")

set(SCFA_ROOT "${SOURCE_DIR}")
cmake_path(GET APP STEM LAST_ONLY _app_name)
set(_work "${APP}.new")
set(_macos "${_work}/Contents/MacOS")
set(_resources "${_work}/Contents/Resources")
scfa_made("${_work}")
scfa_delete("${_work}" IN "${DATA_DIR}" WHY "a new bundle must contain only this build's files")
file(MAKE_DIRECTORY "${_macos}" "${_resources}")

# The engine finds its libraries, its data and the server beside its own program.
file(COPY "${CLIENT}" DESTINATION "${_macos}" USE_SOURCE_PERMISSIONS)
file(COPY "${SETUP}" DESTINATION "${_macos}" USE_SOURCE_PERMISSIONS)
if(SERVER)
  file(COPY "${SERVER}" DESTINATION "${_macos}" USE_SOURCE_PERMISSIONS)
endif()
scfa_glob_pattern(pattern "${DATA_DIR}")
file(GLOB _libraries "${pattern}/*.dylib")
if(NOT _libraries)
  scfa_fault(file-stays FOUND "No libraries beside ${CLIENT}" NEEDED "the client's copies of MoltenVK and DXC"
    NEXT "Build the client before making its app bundle")
endif()
file(COPY ${_libraries} DESTINATION "${_macos}" FOLLOW_SYMLINK_CHAIN)
# MoltenVK comes for Intel too, which the game is not built for: only what the client itself is for stays.
scfa_ask(_arch WHY "the architecture of the executable sets the architecture of the bundle" ENDS 0
  COMMAND xcrun lipo -archs "${CLIENT}")
foreach(_library IN LISTS _libraries)
  cmake_path(GET _library FILENAME _library)
  scfa_ask(_archs WHY "check whether the library needs thinning for the app's processor" ENDS 0
    COMMAND xcrun lipo -archs "${_macos}/${_library}")
  if(NOT _archs STREQUAL _arch AND NOT IS_SYMLINK "${_macos}/${_library}")
    scfa_run(WHY "the app ships libraries for the same architecture as the executable"
      COMMAND xcrun lipo "${_macos}/${_library}" -thin "${_arch}" -output "${_macos}/${_library}")
  endif()
endforeach()
# macOS takes each file beside the programs for a program and keeps its signature in the file's attributes, which many
# unpackers lose: the app was then "damaged". In Resources the data is sealed by the app's own list, and a link lets
# the engine find it beside its program.
foreach(_data scfa scfa-lua.nx2 scfa-ui.nx2)
  if(EXISTS "${DATA_DIR}/${_data}")
    file(COPY "${DATA_DIR}/${_data}" DESTINATION "${_resources}")
    file(CREATE_LINK "../Resources/${_data}" "${_macos}/${_data}" SYMBOLIC)
  else()
    scfa_fault(file-stays FOUND "No ${_data} beside ${CLIENT}" NEEDED "the data the engine reads beside its executable"
      NEXT "Build the client and its data before making its app bundle")
  endif()
endforeach()
# FAF's client can update its game files independently of the app: the launcher has the list that the engine reports.
file(STRINGS "${BUILD_INFO}" _tested_line REGEX "^#define SCFA_TESTED_GAME_VERSIONS ")
string(REGEX MATCH "[0-9,]+" SCFA_APP_GAME_VERSIONS "${_tested_line}")
if(SCFA_APP_GAME_VERSIONS STREQUAL "")
  scfa_fault(file-stays FOUND "${BUILD_INFO} has no SCFA_TESTED_GAME_VERSIONS"
    NEEDED "the versions of FAF's game files that the app starts with" NEXT "Build the client for this version")
endif()
file(READ "${SOURCE_DIR}/tools/release/macos/launcher.sh" _launcher)
string(CONFIGURE "${_launcher}" _launcher @ONLY)
scfa_write("${_macos}/ForgedAlliance" CONTENT "${_launcher}"
  WHY "the app starts this script, which names the game versions it accepts")
file(CHMOD "${_macos}/ForgedAlliance" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE
     WORLD_READ WORLD_EXECUTE)

file(COPY_FILE "${ICON}" "${_resources}/AppIcon.icns")
file(COPY "${DATA_DIR}/licenses" DESTINATION "${_resources}")

# The version the build shows players (Finder's Get Info shows it), and its numbers for CFBundleVersion.
file(STRINGS "${BUILD_INFO}" _shown_line REGEX "^#define SCFA_BUILD_SHOWN ")
file(STRINGS "${BUILD_INFO}" _numbers_line REGEX "^#define SCFA_BUILD_VERSION_NUMBERS ")
string(REGEX REPLACE "^#define SCFA_BUILD_SHOWN \"(.*)\"$" "\\1" SCFA_APP_SHOWN "${_shown_line}")
string(REGEX REPLACE "^#define SCFA_BUILD_VERSION_NUMBERS ([0-9]+),([0-9]+),([0-9]+),[0-9]+$" "\\1.\\2.\\3"
       SCFA_APP_NUMBERS "${_numbers_line}")
if(NOT SCFA_APP_SHOWN OR NOT SCFA_APP_NUMBERS MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$")
  scfa_fault(file-stays FOUND "${BUILD_INFO} has no SCFA_BUILD_SHOWN or SCFA_BUILD_VERSION_NUMBERS"
    NEEDED "the version the executable reports and macOS shows for this bundle" NEXT "Build the client for this version")
endif()
set(SCFA_APP_NAME "${_app_name}")
set(SCFA_APP_IDENTIFIER io.github.draiget.scfa-re)
set(SCFA_APP_PROGRAM ForgedAlliance)
set(SCFA_APP_MIN_MACOS "${MIN_MACOS}")
file(READ "${SOURCE_DIR}/tools/release/macos/Info.plist.in" _plist)
string(CONFIGURE "${_plist}" _plist @ONLY)
scfa_write("${_work}/Contents/Info.plist" CONTENT "${_plist}" WHY "macOS reads the executable and app version here")

# Everything in the app at once (--deep): the programs and libraries, then the app with its data. A Developer ID gets the hardened runtime and a timestamp, as
# notarization asks; "-" signs for this Mac only.
set(_sign codesign --force --deep --sign "${IDENTITY}")
if(NOT IDENTITY STREQUAL "-")
  list(APPEND _sign --options runtime --timestamp)
endif()
scfa_run(WHY "macOS verifies the signature of the app and its libraries" COMMAND ${_sign} "${_work}")

scfa_made("${APP}")
scfa_delete("${APP}" IN "${DATA_DIR}" WHY "replace the old bundle now that its replacement is signed")
file(RENAME "${_work}" "${APP}")
message(STATUS "Built ${APP} (${SCFA_APP_SHOWN})")
