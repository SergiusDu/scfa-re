# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Run the Mac app's launcher with a stand-in for the game, from outside both the app and FAF's folder.
#   cmake -DWORK=<a folder of its own> -P tests/launch/macos-launcher.cmake
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#marks
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
if(NOT IS_ABSOLUTE "${WORK}")
  scfa_fault(test-inputs FOUND "Give WORK the full path of a folder for the launcher test"
    NEEDED "WORK as the full path of a folder"
    NEXT "Say -DWORK with the full path of a folder of its own")
endif()
set(app "${WORK}/Mac app")
set(bin "${WORK}/FAF data/bin")
set(home "${WORK}/Player")
file(MAKE_DIRECTORY "${app}" "${bin}" "${home}")
scfa_mark(mark_failed "${WORK}")
if(mark_failed)
  scfa_fault(file-stays FOUND "${WORK} could not be marked: ${mark_failed}"
    NEEDED "a folder that the next run may delete from"
    NEXT "Look whether the folder of the test can be written to")
endif()
set(launcher_log "${home}/Library/Logs/scfa-re/launcher.log")
scfa_delete("${launcher_log}" IN "${WORK}" WHY "a log of an earlier launch would count for this one")
set(SCFA_APP_GAME_VERSIONS "1234,1236")
file(READ "${CMAKE_CURRENT_LIST_DIR}/../../tools/release/macos/launcher.sh" launcher_text)
string(CONFIGURE "${launcher_text}" launcher_text @ONLY)
scfa_write("${app}/ForgedAlliance" CONTENT "${launcher_text}" WHY "the launcher of the Mac app, with the versions of the test")
scfa_write("${app}/scfa_client" WHY "the stand-in for the game in the app" CONTENT [=[#!/bin/bash
printf '%s\n' "$PWD" "$@"
exit 17
]=])
file(CHMOD "${app}/scfa_client" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
scfa_write("${bin}/init.lua" CONTENT "" WHY "the init file of the stand-in client")
scfa_write("${bin}/ForgedAlliance.exe" CONTENT "" WHY "the stand-in for the client's exe")
scfa_write("${bin}/../fa_path.lua" WHY "the client's fa_path.lua of the test" CONTENT "GameType = \"faf\"\nGameVersion = \"1236\"\n")
set(ENV{HOME} "${home}")
# A stand-in for macOS's dialogs: it writes down the texts and answers as a dialog that was cancelled.
scfa_write("${app}/osascript" WHY "the stand-in for the dialogs of macOS" CONTENT [=[#!/bin/bash
printf '%s\n' "$@" > "${0%/*}/dialog.txt"
exit 1
]=])
file(CHMOD "${app}/osascript" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
set(dialog "${app}/dialog.txt")
scfa_delete("${dialog}" IN "${WORK}" WHY "a dialog text of an earlier launch would count for this one")
set(ENV{PATH} "${app}:$ENV{PATH}")
set(log "${WORK}/game log.txt")
set(args /log "${log}" /gpgnet 127.0.0.1:1234 /savereplay "a replay")
scfa_ask(actual WHY "whether the launcher starts the stand-in game with the client's arguments"
  EACH_END_BECAUSE "the status and the output are looked at below"
  COMMAND bash "${app}/ForgedAlliance" "${bin}/ForgedAlliance.exe" /init init.lua ${args}
  WORKING_DIRECTORY "${WORK}")
set(rc "${actual_END}")
list(JOIN args "\n" passed)
if(NOT rc EQUAL 17 OR NOT actual STREQUAL "${bin}\n/init\n${bin}/init.lua\n${passed}")
  scfa_fault(test-inputs FOUND "FAF did not get the game's exit code, folder and arguments. Exit ${rc}, output: ${actual}"
    NEEDED "the stand-in game started with the client's folder and arguments, ending 17"
    NEXT "Look at what the launcher started the stand-in with")
endif()
if(EXISTS "${launcher_log}" OR EXISTS "${dialog}")
  scfa_fault(test-inputs FOUND "A launch from FAF ran the app's own setup"
    NEEDED "a launch from FAF that runs no setup of the app"
    NEXT "Look at which setup the launcher ran from FAF's start")
endif()

# Without the exe argument the same launcher still prepares its own init folder as it does from Finder.
scfa_write("${home}/Games/scfa/ForgedAlliance/gamedata/units.scd" CONTENT "" WHY "a data file of the stand-in game")
scfa_write("${home}/.faforever/bin/init_faf.lua" CONTENT "" WHY "the init file of the stand-in client")
scfa_write("${home}/.faforever/gamedata/lua.nx2" CONTENT "" WHY "a data file of the stand-in client")
scfa_ask(app_said WHY "whether the app on its own starts the stand-in game"
  EACH_END_BECAUSE "the status is looked at below"
  COMMAND bash "${app}/ForgedAlliance")
set(rc "${app_said_END}")
if(NOT rc EQUAL 17 OR NOT EXISTS "${home}/Library/Caches/scfa-re/init/bin/init_faf.lua")
  scfa_fault(test-inputs FOUND "Opening the app on its own did not start the game with the app's init file"
    NEEDED "the stand-in game started with the app's own init file, ending 17"
    NEXT "Look at what the launcher prepared for a start on its own")
endif()

function(expect_refused mod version init reason)
  scfa_delete("${dialog}" IN "${WORK}" WHY "a dialog text of an earlier launch would count for this one")
  scfa_write("${bin}/../fa_path.lua" WHY "the client's fa_path.lua of the test" CONTENT "GameType = \"${mod}\"\nGameVersion = \"${version}\"\n")
  scfa_ask(refused_said WHY "whether the launcher refuses a start it must not play"
    EACH_END_BECAUSE "the status and the error are looked at below"
    COMMAND bash "${app}/ForgedAlliance" "${bin}/ForgedAlliance.exe" /init "${init}" ERROR_VARIABLE error)
  set(rc "${refused_said_END}")
  if(NOT rc EQUAL 1 OR NOT error MATCHES "${reason}")
    scfa_fault(test-inputs FOUND "Expected a refusal naming ${reason}, got exit ${rc}: ${error}"
      NEEDED "a refusal ending 1 and naming ${reason}"
      NEXT "Look at what the launcher refused, and at the reason it said")
  endif()
  # FAF's client shows the exit code alone, so the player reads the reason in a dialog.
  if(NOT EXISTS "${dialog}")
    scfa_fault(test-inputs FOUND "The refusal naming ${reason} showed no dialog"
      NEEDED "a dialog naming the reason"
      NEXT "Look at what the launcher showed the player")
  endif()
  file(READ "${dialog}" shown)
  if(NOT shown MATCHES "${reason}")
    scfa_fault(test-inputs FOUND "Expected a dialog naming ${reason}, got: ${shown}"
      NEEDED "a dialog naming ${reason}"
      NEXT "Look at the text of the dialog")
  endif()
endfunction()

expect_refused(faf 1235 init.lua 1235) # Between two tested versions.
expect_refused(other 1236 init.lua other)
expect_refused(faf 1236 other.lua "/init init.lua")
