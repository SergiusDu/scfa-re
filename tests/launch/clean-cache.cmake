# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Runs `scfa clean` on a small shared cache of its own with one entry of each part, as a person, a script and an agent
# do: nobody empties what all checkouts share without repeating the size that the list showed.
#   cmake -DWORK=<an empty folder or one of an earlier run> -DCC=<the C compiler of a build> \
#     -P tests/launch/clean-cache.cmake
# docs/development/COMMANDS.md, "Free space".
# The design of the build: https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md

# Engine addition: https://github.com/Draiget/scfa-re/issues/1075
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
if("${WORK}" STREQUAL "" OR (EXISTS "${WORK}" AND NOT EXISTS "${WORK}/made-by-clean-cache.cmake"))
  message(FATAL_ERROR "-DWORK needs an empty place: \"${WORK}\"")
endif()
cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH ROOT)
cmake_path(GET ROOT PARENT_PATH ROOT)
file(REMOVE_RECURSE "${WORK}")
file(WRITE "${WORK}/made-by-clean-cache.cmake" "")
set(ENV{SCFA_CACHE_DIR} "${WORK}/cache")
set(ENV{CCACHE_DIR} "${WORK}/ccache") # never the compiled code of whoever runs this
unset(ENV{SCFA_DOUBLE_CLICK})
set(ENV{SCFA_INSIDE} ON) # no advice behind the output
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/cache/cache.cmake")

set(digest 0123456789abcdef0123456789abcdef)
set(downloads "downloads/${digest}")
set(linker "built/thinlto-${digest}")
set(libraries "built/SDL3-${digest}")
set(points "built/replay-point-${digest}-120")
set(profiles "built/${digest}-profile-test")
set(parts downloads linker libraries points profiles)
set(failed OFF)
set(refused 2)

# Fills the cache: each part has one entry of 3 MB, written once for all of them.
function(fill)
  file(REMOVE_RECURSE "${WORK}/cache")
  if(NOT EXISTS "${WORK}/entry/file")
    string(REPEAT "x" 3000000 text)
    file(WRITE "${WORK}/entry/file" "${text}")
  endif()
  foreach(part IN LISTS parts)
    scfa_cache_lock("${${part}}")
    scfa_cache_store("${${part}}" "${WORK}/entry" file)
    scfa_cache_unlock("${${part}}")
  endforeach()
endfunction()

# Runs `scfa <words>...` and checks its status, a part of its text and which parts are left in the cache.
function(expect what status text left)
  # By -D too: a build of this checkout may name another cache, which counts for the command before the environment.
  execute_process(COMMAND "${CMAKE_COMMAND}" "-DSCFA_CACHE_DIR=${WORK}/cache" -P "${ROOT}/cmake/launch/scfa.cmake" --
      ${ARGN} WORKING_DIRECTORY "${ROOT}"
    RESULT_VARIABLE got OUTPUT_VARIABLE out ERROR_VARIABLE out INPUT_FILE "${WORK}/made-by-clean-cache.cmake")
  set(there "")
  foreach(part IN LISTS parts)
    if(EXISTS "${WORK}/cache/${${part}}")
      list(APPEND there ${part})
    endif()
  endforeach()
  if(got STREQUAL status AND out MATCHES "${text}" AND there STREQUAL left)
    message("ok: ${what}")
  else()
    message("FAILED: ${what}\n  status ${got}, not ${status}; left: ${there}, not: ${left}\n${out}")
    set(failed ON PARENT_SCOPE)
  endif()
endfunction()

fill()
# How much a file takes on the disk is the file system's to say, so the sizes come from the line that the command names.
function(size_of out)
  execute_process(COMMAND "${CMAKE_COMMAND}" "-DSCFA_CACHE_DIR=${WORK}/cache" -P "${ROOT}/cmake/launch/scfa.cmake" --
      clean cache ${ARGN} WORKING_DIRECTORY "${ROOT}" OUTPUT_VARIABLE text ERROR_VARIABLE text
    INPUT_FILE "${WORK}/made-by-clean-cache.cmake" RESULT_VARIABLE status)
  if(NOT status MATCHES "^[02]$") # 2: it only asks for the size
    scfa_fault(program-end FOUND "clean cache ended with ${status}: ${text}" NEEDED "the end 0, or 2 when it only asks for the size"
      NEXT "Look at cmake/launch/commands/clean.cmake")
  endif()
  set(size "none shown")
  if(text MATCHES "--delete ([0-9.]+[KMGT]?B)")
    set(size "${CMAKE_MATCH_1}")
  endif()
  set(${out} "${size}" PARENT_SCOPE)
endfunction()

expect("it only shows, and names the line that deletes" ${refused} "clean cache --delete [0-9.]+[MG]B" "${parts}"
  clean cache)
expect("a dry run names no such line" 0 "frees up to [^\n]+\n[^\n]+ again what is gone\\.\n$" "${parts}"
  --dry-run clean cache)
expect("another size deletes nothing and says the new one" ${refused} "It is [0-9.]+[MG]B now, not 99GB" "${parts}"
  clean cache --delete 99GB)
set(ENV{SCFA_DOUBLE_CLICK} ON)
expect("a wrong size counts behind a double click too" ${refused} "not 99GB" "${parts}" clean cache --delete 99GB)
unset(ENV{SCFA_DOUBLE_CLICK})
expect("--delete alone is no size" ${refused} "--delete needs" "${parts}" clean cache --delete)
expect("an empty size is none" ${refused} "--delete needs" "${parts}" clean cache "--delete=")
expect("a wrong part names the right ones" ${refused} "objects, linker, libraries" "${parts}" clean cache all)
size_of(size linker)
expect("one part leaves the others" 0 "Deletes:" "downloads;libraries;points;profiles"
  clean cache linker --delete ${size})
size_of(size)
expect("the rest goes, but for the profile" 0 "Deletes:" "profiles" clean cache --delete ${size})
expect("the profile only by its name" ${refused} "comes back only when .*clean cache profiles --delete" "profiles"
  clean cache profiles)
size_of(size profiles)
expect("and then it goes" 0 "Deletes:" "" clean cache profiles --delete ${size})
# ---- the compiled code of each kind of build, in a folder of its own ----
find_program(kind_ccache ccache NO_CACHE OPTIONAL)
if(NOT kind_ccache OR NOT EXISTS "${CC}")
  scfa_fault(cache-used FOUND "ccache on PATH is \"${kind_ccache}\", and -DCC=\"${CC}\" is no file"
    NEEDED "ccache and the C compiler of the build that runs the test, to fill the folders of the kinds of build"
    NEXT "Start it by ctest, which hands the compiler over, where the builds run: they bring ccache")
endif()
set(kinds "one/one/dev" "two/two/play")
file(MAKE_DIRECTORY "${WORK}/entry-kind")
scfa_ask(kind_source WHY "an empty source to compile through ccache into a folder of one kind of build" ENDS 0
  COMMAND "${CMAKE_COMMAND}" -E touch "${WORK}/entry-kind/kind.c")
foreach(kind IN LISTS kinds)
  set(ENV{CCACHE_NAMESPACE} scfa-re)
  scfa_ask(kind_object WHY "an object of this project in the folder of one kind of build" ENDS 0
    COMMAND "${kind_ccache}" "cache_dir=${WORK}/cache/objects/${kind}" "${CC}" -c
      "${WORK}/entry-kind/kind.c" -o "${WORK}/entry-kind/kind.o")
  unset(ENV{CCACHE_NAMESPACE})
endforeach()
expect("the folder of one kind of build is listed" ${refused} "one/one/dev" "" clean cache objects)
expect("the folder of the other kind of build is listed too" ${refused} "two/two/play" "" clean cache objects)
size_of(size objects)
expect("every folder of a kind of build is emptied" 0 "Deletes:" "" clean cache objects --delete ${size})
expect("no compiled code of a kind of build is left" 0 "nothing to delete" "" clean cache objects)
expect("an empty cache is no fault" 0 "nothing to delete" "" clean cache)

if(failed)
  message(FATAL_ERROR "What all checkouts share can go by accident, or cannot go on purpose.")
endif()
