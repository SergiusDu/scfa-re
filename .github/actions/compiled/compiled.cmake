include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# The steps of .github/actions/compiled around the restore of the entry. Which object fits is decided by
# SCFA_COMPILER_CACHE and SCFA_LINKER_CACHE alone (cmake/options/compile/compiler-cache.cmake, cmake/cache/link-cache.cmake), here as on
# a developer's computer. tmp/compiled.cmake turns them on: the configure of the job takes it with -C.
#
#   PART=<part> SAVES=<true|false> [ENTRY=<key>] cmake -DWHEN=<before|taken|after> -P compiled.cmake
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

set(root "${CMAKE_CURRENT_LIST_DIR}/../../..")
include("${root}/cmake/base/tools/versions.cmake")
include("${root}/cmake/base/run/environment.cmake")
include("${root}/cmake/cache/judge-use.cmake")
# What the job says; each step leaves out some of it.
scfa_environment(part PART)
scfa_environment(its_folder CCACHE_DIR)
scfa_environment(entry ENTRY)
scfa_environment(saves SAVES)
scfa_environment(compiled COMPILED)
scfa_environment(since COMPILED_SINCE)
scfa_environment(its_version COMPILED_VERSION)
scfa_environment(workspace GITHUB_WORKSPACE) # the job's checkout; this script starts in the action's own
file(TO_CMAKE_PATH "${workspace}/tmp/compiled" folder)
set(options "${folder}.cmake") # not in the entry

# How large the rest of the entry is, what the linker keeps and what is built once (cmake/cache/build-once.cmake), and in
# <folder>/objects/begun.txt how large it was when it began.
set(begun "${folder}/objects/begun.txt")
set(rest "${folder}/shared/built/thinlto-*" "${folder}/shared/built/dxc-*"
  "${folder}/shared/built/ffmpeg-*")
function(size_of_rest out)
  file(GLOB folders ${rest})
  list(TRANSFORM folders APPEND "/*")
  file(GLOB_RECURSE files ${folders})
  set(bytes 0)
  foreach(file IN LISTS files)
    file(SIZE "${file}" size)
    math(EXPR bytes "${bytes} + ${size}")
  endforeach()
  math(EXPR bytes "${bytes} / 1048576")
  set(${out} ${bytes} PARENT_SCOPE)
endfunction()

# One row of cmake/settings/github-cache-entries.cmake. That of this part sets `megabytes`, the most that its entry may have.
function(scfa_cache_kind kind)
  if(kind STREQUAL "compiled-${part}-")
    cmake_parse_arguments(PARSE_ARGV 1 row "" "MOST;NEWEST_OF;TWICE" "WRITER")
    set(megabytes "${row_MOST}" PARENT_SCOPE)
  endif()
endfunction()

# Below, ccache is told its size and empties its counters. It must be the one of this job, never that of a developer.
if(NOT WHEN STREQUAL "before" AND NOT its_folder STREQUAL "${folder}/objects")
  message(FATAL_ERROR "CCACHE_DIR is \"${its_folder}\" and not ${folder}/objects, as the step before sets it")
endif()

if(WHEN STREQUAL "before")
  if(part MATCHES "^android-")
    scfa_tool_of(compiler ANDROID ndk RELEASE)
  elseif(part MATCHES "^(linux|macos|windows)-")
    string(TOUPPER "${CMAKE_MATCH_1}" system)
    scfa_tool_of(compiler ${system} llvm RELEASE)
  else()
    message(FATAL_ERROR "part: \"${part}\" begins with no system")
  endif()
  file(APPEND "$ENV{GITHUB_OUTPUT}" "compiler=${compiler}\n"
    "version=${compiler}-$ENV{GITHUB_RUN_ID}-$ENV{GITHUB_RUN_ATTEMPT}\n")
  file(APPEND "$ENV{GITHUB_ENV}" "CCACHE_DIR=${folder}/objects\n" "SCFA_CHECK_SETTINGS=${options}\n"
    "COMPILED_VERSION=${compiler}-$ENV{GITHUB_RUN_ID}-$ENV{GITHUB_RUN_ATTEMPT}\n")
  # The ccache of cmake/settings/tools.cmake, on each system the same way.
  execute_process(COMMAND "${CMAKE_COMMAND}" -DTOOLS=ccache "-DFOLDER=$ENV{RUNNER_TEMP}/build-tools"
    "-DPATHS=$ENV{GITHUB_PATH}" "-DVARIABLES=$ENV{GITHUB_ENV}" -P "${root}/cmake/launch/job-tools.cmake"
    COMMAND_ERROR_IS_FATAL ANY)
  return()
endif()

if(WHEN STREQUAL "taken")
  if(entry STREQUAL "" AND NOT saves STREQUAL "true")
    # To look for each object and to keep it costs time, and here nothing comes of it.
    message(NOTICE "::notice title=Compiled code (${part})::master has kept none for this compiler, so all is compiled")
    file(WRITE "${options}" "# Nothing to take\n")
    file(APPEND "$ENV{GITHUB_ENV}" "COMPILED=OFF\n")
    return()
  endif()
  set(megabytes "")
  include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/settings/github-cache-entries.cmake")
  if(megabytes STREQUAL "")
    scfa_fault(workflow-cache-stores FOUND "compiled-${part}- has no row in cmake/settings/github-cache-entries.cmake"
      NEEDED "a row with the megabytes of each entry that a job keeps" NEXT "Add the row of this part")
  endif()
  # Nobody can tell which of these files a build has used. So on master they begin anew, before the build, when a
  # fifth of them can be old ones.
  if(saves STREQUAL "true" AND EXISTS "${begun}")
    file(READ "${begun}" first)
    size_of_rest(now)
    math(EXPR most "${first} * 5 / 4")
    if(now GREATER most)
      message(NOTICE "The linker's cache and what is built once begin anew: grown from ${first} to ${now} MB")
      file(GLOB old ${rest})
      file(REMOVE_RECURSE ${old})
      file(REMOVE "${begun}")
    endif()
  endif()
  find_program(ccache ccache REQUIRED NO_CACHE)
  file(MAKE_DIRECTORY "${folder}/objects" "${folder}/shared")
  # Not compressed: GitHub's action packs the whole entry, and so finds what the objects have in common. The entry of the
  # Linux client went from 108 to 81 MB, that of Android's simulation from 366 to 331. The objects take up to seven times
  # their entry here, and the limit leaves room.
  math(EXPR most "${megabytes} * 8")
  execute_process(COMMAND "${ccache}" --set-config compression=false COMMAND_ERROR_IS_FATAL ANY)
  execute_process(COMMAND "${ccache}" --max-size=${most}M COMMAND_ERROR_IS_FATAL ANY)
  execute_process(COMMAND "${ccache}" --zero-stats COMMAND_ERROR_IS_FATAL ANY)
  string(TIMESTAMP now "%s" UTC)
  file(APPEND "$ENV{GITHUB_ENV}" "COMPILED=ON\n" "COMPILED_SINCE=${now}\n")
  # SCFA_CACHE_DIR names the folder of the rest. As an option of this build it reaches no test.
  file(WRITE "${options}" "set(SCFA_COMPILER_CACHE ON CACHE BOOL \"\" FORCE)
set(SCFA_LINKER_CACHE ON CACHE BOOL \"\" FORCE)
set(SCFA_CACHE_DIR [[${folder}/shared]] CACHE PATH \"\" FORCE)\n")
  message(NOTICE "Compiled code (${part}): from ${entry}")
  return()
endif()

if(NOT WHEN STREQUAL "after")
  message(FATAL_ERROR "WHEN: \"${WHEN}\" is none of before, taken and after")
endif()
if(NOT compiled STREQUAL "ON")
  return()
endif()
find_program(ccache ccache REQUIRED NO_CACHE)
execute_process(COMMAND "${ccache}" --print-stats OUTPUT_VARIABLE statistics COMMAND_ERROR_IS_FATAL ANY)
file(TO_CMAKE_PATH "${workspace}/build" builds)
file(GLOB records "${builds}/*/record")
scfa_judge_cache_use(hits cache_miss "${part}" "${statistics}" ${records})
math(EXPR all "${hits} + ${cache_miss}")
# What the objects were made with, all that can change every one of them at once. It lies in the entry.
file(GLOB_RECURSE files LIST_DIRECTORIES OFF "${root}/cmake/*")
if(EXISTS /var/lib/dpkg/status) # the packages of a container
  list(APPEND files /var/lib/dpkg/status)
endif()
scfa_environment(image ImageVersion) # what GitHub has installed
string(REGEX REPLACE "-[0-9]+-[0-9]+$" "" with "${its_version}") # it ends with the number of the run
string(APPEND with " ${image}")
foreach(file IN LISTS files)
  file(SHA256 "${file}" digest)
  string(APPEND with " ${digest}")
endforeach()
string(SHA256 with "${with}")
set(made "${folder}/objects/made-with.txt")
set(before "")
if(EXISTS "${made}")
  file(READ "${made}" before)
endif()
scfa_judge_cache_reuse("${part}" ${hits} ${cache_miss} "${with}" "${before}")
file(WRITE "${made}" "${with}")
if(NOT statistics MATCHES "(^|\n)cleanups_performed\t([0-9]+)")
  message(FATAL_ERROR "ccache --print-stats does not say cleanups_performed")
endif()
set(cleanups_performed "${CMAKE_MATCH_2}")
if(cleanups_performed GREATER 0)
  message(NOTICE "::warning title=Compiled code (${part})::The objects of one build do not fit into the row of \
cmake/settings/github-cache-entries.cmake, so the next build compiles what was thrown out")
endif()
math(EXPR share "100 * ${hits} / ${all}")
# What this build did not use belongs to sources that are gone: a hit renews the time that this goes by.
string(TIMESTAMP now "%s" UTC)
math(EXPR age "${now} - ${since} + 1")
execute_process(COMMAND "${ccache}" --evict-older-than ${age}s OUTPUT_QUIET COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${ccache}" --print-stats OUTPUT_VARIABLE statistics COMMAND_ERROR_IS_FATAL ANY)
string(REGEX MATCH "cache_size_kibibyte\t([0-9]+)" size "${statistics}")
math(EXPR size "${CMAKE_MATCH_1} / 1024")
size_of_rest(others)
if(NOT EXISTS "${begun}")
  file(WRITE "${begun}" ${others})
endif()
message(NOTICE "::notice title=Compiled code (${part})::${share} % of ${all} objects came from the cache, \
${cache_miss} were compiled. This build's objects take ${size} MB, the rest ${others} MB")
if(saves STREQUAL "true" AND cache_miss GREATER 0)
  file(APPEND "$ENV{GITHUB_OUTPUT}" "save=true\n" "version=${its_version}\n")
endif()
