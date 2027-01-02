# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# FAF's Java client starts the Linux download through scfa-launch, with stand-ins for the game and for Wine.
#   cmake -DWORK=<a folder of its own> -P tests/launch/faf-client-linux.cmake
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#marks
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
if(NOT IS_ABSOLUTE "${WORK}")
  scfa_fault(test-inputs FOUND "Give WORK the full path of a folder for the launcher test"
    NEEDED "WORK as the full path of a folder"
    NEXT "Say -DWORK with the full path of a folder of its own")
endif()
set(engine "${WORK}/The engine")
set(data "${WORK}/FAF data")
set(home "${WORK}/Player")
set(tools "${WORK}/tools")
scfa_mark(mark_failed "${WORK}")
if(mark_failed)
  scfa_fault(file-stays FOUND "${WORK} could not be marked: ${mark_failed}"
    NEEDED "a folder that the next run may delete from"
    NEXT "Look whether the folder of the test can be written to")
endif()
foreach(folder IN ITEMS "${engine}" "${data}" "${home}" "${tools}")
  scfa_delete("${folder}" IN "${WORK}" WHY "a folder of an earlier run would count for this one")
endforeach()
file(MAKE_DIRECTORY "${engine}" "${home}/Games/FA/gamedata" "${home}/vault")
file(COPY_FILE "${CMAKE_CURRENT_LIST_DIR}/../../tools/release/linux/scfa-launch" "${engine}/scfa-launch")

function(program file text)
  scfa_write("${file}" WHY "a stand-in program of the launcher test" CONTENT "#!/bin/sh\n${text}\n")
  file(CHMOD "${file}" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
endfunction()
program("${engine}/ForgedAlliance" "printf '%s\\n' engine \"$@\"\nexit 17")
program("${tools}/old-wine" "printf '%s\\n' wine \"$@\"\nexit 18")
program("${tools}/zenity" "printf '%s\\n' \"$@\" > '${WORK}/window.txt'")
set(ENV{PATH} "${tools}:$ENV{PATH}")
set(ENV{HOME} "${home}")
set(ENV{DISPLAY} ":0")
unset(ENV{XDG_DATA_HOME})
foreach(name SCFA_FA_PATH SCFA_DATA_DIR SCFA_VAULT_PATH)
  unset(ENV{${name}})
endforeach()

# The client downloads the files of the mod it starts and no others.
function(client_downloads) # the mods
  scfa_delete("${data}/bin" IN "${WORK}" WHY "the files of an earlier download would count for this one")
  scfa_delete("${data}/gamedata" IN "${WORK}" WHY "the files of an earlier download would count for this one")
  foreach(mod IN LISTS ARGN)
    scfa_write("${data}/bin/init_${mod}.lua" WHY "the init file of a downloaded mod" CONTENT "-- ${mod}\n")
    scfa_write("${data}/gamedata/lua.${archives_of_${mod}}" CONTENT "" WHY "a game data file of a downloaded mod")
  endforeach()
  scfa_write("${data}/bin/ForgedAlliance.exe" CONTENT "" WHY "the stand-in for the client's exe")
endfunction()
set(archives_of_faf nx2)
set(archives_of_coop nx2)
set(archives_of_fafbeta nx4)
set(archives_of_fafdevelop nx5)
set(exe "${data}/bin/ForgedAlliance.exe")

# The client copies the mod's init file and writes the version. With its "relative game paths" (for Wine) the paths in
# fa_path.lua start at the home folder.
function(client_prepares mod version)
  file(COPY_FILE "${data}/bin/init_${mod}.lua" "${data}/bin/init.lua")
  scfa_write("${data}/fa_path.lua" WHY "the fa_path.lua that the client prepares"
    CONTENT "fa_path = \"/Games/FA\"\ncustom_vault_path = \"/vault\"\n"
    "GameType = \"${mod}\"\nGameVersion = \"${version}\"\n")
endfunction()

function(start) # ARGN: options before the exe; sets rc, output, error and window
  scfa_delete("${WORK}/window.txt" IN "${WORK}" WHY "a window text of an earlier start would count for this one")
  scfa_ask(output WHY "what the launcher starts the stand-in with"
    EACH_END_BECAUSE "the status, the output, the error and the window are looked at by the callers"
    COMMAND sh "${engine}/scfa-launch" ${ARGN} "${exe}" ${from_client} WORKING_DIRECTORY "${WORK}"
    ERROR_VARIABLE error)
  set(rc "${output_END}")
  if(output)
    string(APPEND output "\n") # scfa_ask strips the trailing line end that the callers' patterns end with
  endif()
  set(window "")
  if(EXISTS "${WORK}/window.txt")
    file(READ "${WORK}/window.txt" window)
  endif()
  return(PROPAGATE rc output error window)
endfunction()

set(rest /nobugreport /log "${WORK}/game log.txt" /gpgnet 127.0.0.1:1234 /savereplay "gpgnet://127.0.0.1:5/6/A b")
set(from_client /init init.lua ${rest})
list(JOIN rest "\n" passed)
scfa_write("${engine}/faf-game-versions" WHY "the versions that this engine plays" CONTENT "3835 3841\n")

function(expect_engine mod)
  start(${ARGN})
  if(NOT rc EQUAL 17 OR NOT output MATCHES "^engine\n/init\n([^\n]+)/bin/init_${mod}[.]lua\n(.*)\n$" OR
     NOT CMAKE_MATCH_2 STREQUAL passed OR window)
    scfa_fault(test-inputs FOUND "${mod}: the engine did not get FAF's arguments. Exit ${rc}: ${output}${error}${window}"
      NEEDED "the engine started with FAF's arguments"
      NEXT "Look at what the launcher started the engine with")
  endif()
  set(init "${CMAKE_MATCH_1}")
  file(READ "${init}/fa_path.lua" paths)
  foreach(part "fa_path = \"${home}/Games/FA\"" "custom_vault_path = \"${home}/vault\"" "GameType = \"${mod}\"")
    string(FIND "${paths}" "${part}" at)
    if(at EQUAL -1)
      scfa_fault(test-inputs FOUND "${mod}: no ${part} in ${paths}"
        NEEDED "the fa_path.lua naming ${part}"
        NEXT "Look at the fa_path.lua that the launcher wrote")
    endif()
  endforeach()
  file(READ_SYMLINK "${init}/gamedata" linked)
  if(NOT linked STREQUAL "${data}/gamedata")
    scfa_fault(test-inputs FOUND "${mod}: the game data is ${linked}"
      NEEDED "the game data linked from the client's folder"
      NEXT "Look at where the launcher linked the game data")
  endif()
endfunction()

foreach(mod faf fafbeta fafdevelop)
  client_downloads(${mod})
  client_prepares(${mod} 3841)
  expect_engine(${mod})
endforeach()
client_downloads(faf fafbeta fafdevelop coop)
foreach(mod faf fafbeta fafdevelop)
  client_prepares(${mod} 3841)
  expect_engine(${mod})
endforeach()
client_prepares(faf 3835) # the oldest one, and the option for others changes nothing
expect_engine(faf --else old-wine)

# What the engine does not play: with --else it goes on unchanged, and without it the player reads why.
function(expect_other reason)
  start(--else "old-wine --flag")
  if(NOT rc EQUAL 18 OR NOT output STREQUAL "wine\n--flag\n${exe}\n/init\ninit.lua\n${passed}\n" OR window OR
     NOT error MATCHES "${reason}")
    scfa_fault(test-inputs FOUND "${reason}: FAF's exe did not get everything. Exit ${rc}: ${output}${error}${window}"
      NEEDED "FAF's exe started unchanged, with the flag of the stand-in Wine"
      NEXT "Look at what the launcher started for the exe")
  endif()
  start()
  if(NOT rc EQUAL 1 OR output OR NOT error MATCHES "${reason}" OR NOT window MATCHES "${reason}")
    scfa_fault(test-inputs FOUND "${reason}: expected a refusal in a window. Exit ${rc}: ${output}${error}${window}"
      NEEDED "a refusal ending 1, in a window, naming the reason"
      NEXT "Look at what the launcher refused, and at the window it opened")
  endif()
endfunction()
client_prepares(faf 3842)
expect_other("version is 3842 and this engine plays 3835 to 3841")
client_prepares(faf 3834)
expect_other("version is 3834")
client_prepares(faf "")
expect_other("version is 0")
client_prepares(coop 3841)
expect_other("only games of FAF, FAF Beta and FAF Develop")

# An engine built from the sources has no file of versions and takes each one.
scfa_delete("${engine}/faf-game-versions" IN "${WORK}" WHY "an engine built from the sources has no file of versions")
client_prepares(faf 3842)
expect_engine(faf)
scfa_delete("${engine}/ForgedAlliance" IN "${WORK}" WHY "without an engine the launcher has nothing to start")
expect_other("no engine at")

# Without FAF's exe the launcher starts as from the menu, and a fault opens no window there.
program("${engine}/ForgedAlliance" "printf '%s\\n' engine \"$@\"\nexit 17")
scfa_ask(output WHY "what a start from the menu starts the stand-in with"
  EACH_END_BECAUSE "the status and the output are looked at below"
  COMMAND sh "${engine}/scfa-launch" --faf-data "${data}" /windowed)
set(rc "${output_END}")
if(output)
  string(APPEND output "\n") # scfa_ask strips the trailing line end that the pattern below ends with
endif()
if(NOT rc EQUAL 17 OR NOT output MATCHES "/bin/init_faf[.]lua\n/windowed\n$")
  scfa_fault(test-inputs FOUND "A start from the menu changed. Exit ${rc}: ${output}"
    NEEDED "a start from the menu unchanged"
    NEXT "Look at what the launcher started from the menu")
endif()
scfa_delete("${WORK}/window.txt" IN "${WORK}" WHY "a window text of an earlier start would count for this one")
scfa_ask(menu_said WHY "whether a fault outside FAF's client opens no window"
  EACH_END_BECAUSE "the status and the error are looked at below"
  COMMAND sh "${engine}/scfa-launch" --faf-data "${WORK}/none" ERROR_VARIABLE error)
set(rc "${menu_said_END}")
if(NOT rc EQUAL 1 OR EXISTS "${WORK}/window.txt")
  scfa_fault(test-inputs FOUND "A fault outside FAF's client opened a window. Exit ${rc}: ${error}"
    NEEDED "a fault outside the client that opens no window"
    NEXT "Look at where the launcher opened its window")
endif()
