include("${CMAKE_CURRENT_LIST_DIR}/../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Looks whether the finished Android app has the engine's files, and libraries that Android can load:
#
#   cmake -DAPK=<file> -DWORK=<folder> [-DREADELF=<program> -DNM=<program> -DCALLED=<names>] -P cmake/launch/check-apk.cmake
#
# <WORK> is made anew and holds the unpacked libraries. The two programs are the NDK's when nobody names others, and the
# functions that Java looks up by name, CALLED, are those that the engine's sources name. Gradle packs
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
# generator's Java brings libraries of its own, which the app unpacks.
set(libraries "${names}")
list(FILTER libraries INCLUDE REGEX "^(lib/arm64-v8a|assets/map-java)/.+[.]so$")
if(NOT "${libraries}" MATCHES "assets/map-java/[^;]*/libjvm[.]so(;|$)")
  list(APPEND wrong "it has no Java for the map generator")
endif()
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

# Java looks up our functions by name, and cmake/settings/fast.cmake hides names: SDL_main, which SDL's activity starts, and
# each one without JNIEXPORT, in the form that people get.
if(NOT DEFINED CALLED)
  include("${CMAKE_CURRENT_LIST_DIR}/../base/files/glob.cmake")
  cmake_path(SET sources NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../../src")
  scfa_glob_pattern(pattern "${sources}")
  file(GLOB_RECURSE files "${pattern}/*.cpp")
  set(CALLED "")
  foreach(file IN LISTS files)
    file(STRINGS "${file}" lines REGEX "Java_[A-Za-z0-9_]+")
    string(REGEX MATCHALL "Java_[A-Za-z0-9_]+" called "${lines}")
    list(APPEND CALLED ${called})
  endforeach()
  list(REMOVE_DUPLICATES CALLED)
endif()
if(NOT CALLED)
  list(APPEND wrong "the sources of the engine name no function for Java")
endif()
set(ours "${libraries}")
list(FILTER ours INCLUDE REGEX "^lib/arm64-v8a/libscfa_[^/]+[.]so$")
set(shown "")
foreach(library IN LISTS ours)
  scfa_ask(exported WHY "which names ${library} shows to Java" ENDS 0 COMMAND "${NM}" -D --defined-only "${WORK}/${library}")
  string(APPEND shown "${exported}\n")
  if(library STREQUAL client AND NOT "${exported}\n" MATCHES " SDL_main\n")
    list(APPEND wrong "${client} does not export SDL_main")
  endif()
endforeach()
foreach(name IN LISTS CALLED)
  if(NOT shown MATCHES " ${name}\n")
    list(APPEND wrong "none of our libraries exports ${name}")
  endif()
endforeach()
if(wrong)
  list(JOIN wrong ", " wrong)
  scfa_fault(app-whole FOUND "${APK}: ${wrong}" NEEDED "the engine's files, and libraries that every phone can load"
    NEXT "Look what the build folder of -PscfaBuildDir has: Gradle packs the app from there")
endif()
list(LENGTH libraries count)
message(STATUS "The app has its files, and its ${count} libraries of the engine load")
