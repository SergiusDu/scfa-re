include("${CMAKE_CURRENT_LIST_DIR}/../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Looks whether the finished Android app has the engine's files, and libraries that Android can load:
#
#   cmake -DAPK=<file> -DWORK=<folder> [-DREADELF=<program> -DNM=<program>] -P cmake/launch/check-apk.cmake
#
# <WORK> is made anew and holds the unpacked libraries. The two programs are the NDK's when nobody names others. Gradle packs
# whatever the build folder has and says nothing of a file that is not there, so a player would be the first to see it.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")
if(NOT DEFINED READELF)
  include("${CMAKE_CURRENT_LIST_DIR}/../base/files/glob.cmake")
  include("${CMAKE_CURRENT_LIST_DIR}/../base/toolchains/ndk.cmake")
  scfa_find_android_ndk(ndk)
  scfa_glob_pattern(pattern "${ndk}")
  file(GLOB folders "${pattern}/toolchains/llvm/prebuilt/*/bin")
  find_program(READELF llvm-readelf PATHS ${folders} NO_DEFAULT_PATH REQUIRED)
  find_program(NM llvm-nm PATHS ${folders} NO_DEFAULT_PATH REQUIRED)
endif()

scfa_ask(names WHY "which files the app has" ENDS 0 COMMAND "${CMAKE_COMMAND}" -E tar tf "${APK}")
string(REPLACE "\n" ";" names "${names}")
set(client lib/arm64-v8a/libscfa_client.so)
set(wrong "")
foreach(name IN ITEMS assets/engine/scfa-lua.nx2 assets/engine/scfa-ui.nx2 ${client})
  if(NOT name IN_LIST names)
    list(APPEND wrong "it has no ${name}")
  endif()
endforeach()

# Phones with memory pages of 16 KB start no library whose parts are aligned for 4 KB, and Google Play takes none. The map
# generator's Java is left out, as others build it for 4 KB: https://github.com/Draiget/scfa-re/issues/875
set(libraries "${names}")
list(FILTER libraries INCLUDE REGEX "^lib/arm64-v8a/[^/]+[.]so$")
list(REMOVE_ITEM libraries lib/arm64-v8a/libscfa_java.so)
cmake_path(ABSOLUTE_PATH WORK NORMALIZE)
cmake_path(GET WORK PARENT_PATH above)
scfa_delete("${WORK}" WHY "the libraries of an earlier app would be looked at too" IN "${above}")
file(MAKE_DIRECTORY "${WORK}")
cmake_path(ABSOLUTE_PATH APK OUTPUT_VARIABLE archive)
scfa_run(WHY "unpacks the libraries of the app" COMMAND "${CMAKE_COMMAND}" -E tar xf "${archive}" -- ${libraries}
  WORKING_DIRECTORY "${WORK}")
foreach(library IN LISTS libraries)
  scfa_ask(headers WHY "how the parts of ${library} are aligned" ENDS 0 COMMAND "${READELF}" -lW "${WORK}/${library}")
  string(REGEX MATCHALL "(^|\n) *LOAD [^\n]*" loads "${headers}")
  if(NOT loads)
    list(APPEND wrong "${library} has no part that is loaded")
  endif()
  foreach(load IN LISTS loads)
    string(REGEX MATCH "0x[0-9a-f]+ *$" align "${load}")
    if(NOT align OR align LESS 0x4000)
      list(APPEND wrong "${library} has a part aligned to '${align}', and pages have 0x4000")
      break()
    endif()
  endforeach()
endforeach()

if(client IN_LIST libraries)
  scfa_ask(exported WHY "which names the engine shows to Java" ENDS 0 COMMAND "${NM}" -D --defined-only "${WORK}/${client}")
  if(NOT "${exported}\n" MATCHES " SDL_main\n") # SDL's activity looks it up, and cmake/settings/fast.cmake hides names
    list(APPEND wrong "${client} does not export SDL_main")
  endif()
endif()
if(wrong)
  list(JOIN wrong ", " wrong)
  scfa_fault(app-whole FOUND "${APK}: ${wrong}" NEEDED "the engine's files, and libraries that every phone can load"
    NEXT "Look what the build folder of -PscfaBuildDir has: Gradle packs the app from there")
endif()
list(LENGTH libraries count)
message(STATUS "The app has its files, and its ${count} libraries of the engine load")
