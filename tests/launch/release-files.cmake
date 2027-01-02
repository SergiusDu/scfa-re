# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Checks the programs and game data in a release archive.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

# What tools/release/inspect-release.cmake does with whole packages: which files in them it looks at, and what it refuses. With
# small packages of the test's own, and the real program. ReleaseCheckTests.cpp has the checks of a single file. ctest
# runs it as `release_files`:
#
#   cmake -DWORK=<a folder of its own> -P tests/launch/release-files.cmake
#
# It uses no network and writes some kB into WORK, and the program of the checks into build/release-tool.
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
cmake_path(SET ROOT NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..")

set(TAG 2026.11.016)
set(DIRTY ${TAG}-51b37d2-dirty)
set(SCFA_ROOT "${ROOT}")
cmake_path(GET WORK PARENT_PATH build)
scfa_delete("${WORK}" IN "${build}" WHY "start the bounded release fixture without earlier outputs")
scfa_mark(mark_failed "${WORK}")
if(mark_failed)
  scfa_fault(file-stays FOUND "${WORK} could not be marked: ${mark_failed}"
    NEEDED "a fixture folder owned by this checkout" NEXT "Check write access to the test build folder")
endif()
file(MAKE_DIRECTORY "${WORK}/packages")

# Makes the program <file> of a game that says <version>. The label in a program ends with a zero, which CMake writes in no
# text: an archive that is not packed has zeros behind each file.
function(make_game file version)
  scfa_write_file(write_failed "${WORK}/label" "scfa-re, Draiget & contributors, build ${version} x64")
  if(NOT write_failed EQUAL 0)
    scfa_fault(file-stays FOUND "the fixture version label could not be written: ${write_failed}"
      NEEDED "the exact bytes of the label" NEXT "Check the fixture folder permissions")
  endif()
  cmake_path(GET file PARENT_PATH folder)
  file(MAKE_DIRECTORY "${folder}")
  scfa_run(WHY "pack a version label with the archive padding of a program fixture"
    COMMAND "${CMAKE_COMMAND}" -E tar cf "${file}" label WORKING_DIRECTORY "${WORK}")
endfunction()

# Makes the package <name> of the files after it, in the folder <content>.
function(make_package name content)
  set(how czf)
  set(form "")
  if(name MATCHES "\\.(zip|apk)$")
    set(how cf)
    set(form --format=zip)
  endif()
  scfa_run(WHY "pack a small release fixture" COMMAND "${CMAKE_COMMAND}" -E tar ${how} "${WORK}/packages/${name}"
    ${form} -- ${ARGN} WORKING_DIRECTORY "${content}")
endfunction()

# The check has to end with <wanted> and to say <text>.
function(expect what wanted text)
  scfa_ask(said WHY "inspect the ${what} release fixture" ENDS 0 1 3
    COMMAND "${CMAKE_COMMAND}" "-DSCFA_STARTS_ELSEWHERE=release fixture owns its input package paths"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../tools/release/inspect-release.cmake" ${ARGN}
    WORKING_DIRECTORY "${WORK}/packages" ERROR_VARIABLE error)
  string(APPEND said "\n${error}")
  if(NOT said_END EQUAL wanted OR NOT "${said}" MATCHES "${text}")
    scfa_fault(program-end FOUND "${what}: status ${said_END}; ${said}"
      NEEDED "status ${wanted} and the diagnostic '${text}'" NEXT "Check the release inspector against this fixture")
  endif()
endfunction()

# A package for each system that has no version resource, each with files that are no game.
foreach(version IN ITEMS ${TAG} ${DIRTY})
  set(made "${WORK}/${version}")
  make_game("${made}/linux/ForgedAlliance" ${version})
  make_game("${made}/android/lib/arm64-v8a/libscfa_client.so" ${version})
  scfa_write("${made}/android/classes.dex" CONTENT "x" WHY "write a bounded release fixture")
  set(app "Forged Alliance.app/Contents/MacOS")
  make_game("${made}/mac/${app}/scfa_client" ${version})
  scfa_write("${made}/mac/${app}/ForgedAlliance" CONTENT "#!/bin/bash\n" WHY "write a bounded release fixture") # the script that starts the game there
  make_package(${version}-linux-x64.tar.gz "${made}/linux" ./ForgedAlliance)
  make_package(${version}-android-arm64.apk "${made}/android" lib classes.dex)
  make_package(${version}-macos-arm64.zip "${made}/mac" "Forged Alliance.app")
endforeach()

expect("a package for each system" 0 "libscfa_client\\.so.*scfa_client" version ${TAG}
  ${TAG}-linux-x64.tar.gz ${TAG}-android-arm64.apk ${TAG}-macos-arm64.zip)
foreach(package IN ITEMS linux-x64.tar.gz android-arm64.apk macos-arm64.zip)
  expect("changed sources in ${package}" 1 "${DIRTY}" version ${TAG} ${DIRTY}-${package})
endforeach()
expect("one wrong package among right ones" 1 "${DIRTY}-macos" version ${TAG}
  ${TAG}-linux-x64.tar.gz ${DIRTY}-macos-arm64.zip ${TAG}-android-arm64.apk)

# A game by another name, and a Mac app with only its script, are not passed over.
make_game("${WORK}/other/renamed.exe" ${TAG})
make_package(other.zip "${WORK}/other" renamed.exe)
expect("no game in it" 1 "other\\.zip has no game program" version ${TAG} other.zip)
make_package(script.zip "${WORK}/${TAG}/mac" "${app}/ForgedAlliance")
expect("only a script in it" 1 "script\\.zip has no game program" version ${TAG} script.zip)
scfa_write("${WORK}/packages/half.zip" CONTENT "PK" WHY "write a bounded release fixture")
expect("a package that was cut off" 1 "half\\.zip" version ${TAG} half.zip)

# The data of the engine is in the programs for Windows, and not beside them.
expect("a package for Windows without the game" 1 "other\\.zip: has no main_x64\\.exe or main_arm64\\.exe or main\\.exe" embedded-data other.zip)
make_game("${WORK}/loose/main_x64.exe" ${TAG})
scfa_write("${WORK}/loose/scfa/lua/one.lua" CONTENT "x" WHY "write a bounded release fixture")
scfa_write("${WORK}/loose/scfa-ui.nx2" CONTENT "x" WHY "write a bounded release fixture")
make_package(loose.zip "${WORK}/loose" main_x64.exe scfa scfa-ui.nx2)
expect("data beside the game" 1 "loose\\.zip: carries scfa/, scfa-ui\\.nx2 next to the exe" embedded-data loose.zip)
make_package(empty.zip "${WORK}/loose" main_x64.exe)
expect("no data in the game" 1 "empty\\.zip: main_x64\\.exe" embedded-data empty.zip)
make_game("${WORK}/loose/main_arm64.exe" ${TAG})
make_package(arm64.zip "${WORK}/loose" main_arm64.exe)
expect("no data in the game for ARM64" 1 "arm64\\.zip: main_arm64\\.exe" embedded-data arm64.zip)

# The gate has a number of its own for "no", so that a job tells it from a check that broke.
set(replays "")
foreach(id RANGE 1 10)
  list(APPEND replays "{\"id\": ${id}, \"verdict\": \"pass\"}")
endforeach()
list(JOIN replays ", " replays)
scfa_write("${WORK}/packages/good.json" CONTENT "{\"replays\": [${replays}]}" WHY "write a bounded release fixture")
string(REPLACE "\"pass\"" "\"desync\"" replays "${replays}")
scfa_write("${WORK}/packages/bad.json" CONTENT "{\"replays\": [${replays}]}" WHY "write a bounded release fixture")
expect("a good report" 0 "" parity-gate good.json)
expect("a report with new desyncs" 3 "" parity-gate bad.json)
expect("no report" 1 "none\\.json" parity-gate none.json)

expect("a word that is no check" 1 "There is no check 'versions'" versions ${TAG})
expect("no package" 1 "needs 2 words or more" version ${TAG})
scfa_delete("${WORK}" IN "${build}" WHY "the release fixture has finished")
