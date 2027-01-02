# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1070
#
# Says while the game in <BUILD> is built when its stored profile no longer fits the code. It stops nothing: `scfa
# package`, which makes what people download, stops by itself.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#
#   cmake -DBUILD=<build folder> -DREADS=<file for the list of what was read> -P ask-whether-profile-fits.cmake
include("${CMAKE_CURRENT_LIST_DIR}/../../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../options/pgo-share.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/git-variables.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../base/files/write.cmake")

# Writes the list as a compiler does: git's record of what was checked out and the profile's .matches, so that new
# commits and a new profile are looked at. What is not there would have the build ask each time.
function(_scfa_write_what_was_read list profile)
  scfa_ask(log WHY "where git notes what was checked out" EACH_END_BECAUSE "a folder without git has no such list"
    COMMAND git rev-parse --git-path logs/HEAD
    WORKING_DIRECTORY "${CMAKE_CURRENT_FUNCTION_LIST_DIR}" OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  if(NOT log_END EQUAL 0)
    set(log "")
  endif()
  cmake_path(REPLACE_EXTENSION profile LAST_ONLY .matches OUTPUT_VARIABLE recorded)
  set(read "")
  foreach(file IN LISTS log recorded)
    cmake_path(ABSOLUTE_PATH file BASE_DIRECTORY "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
    if(EXISTS "${file}")
      string(REPLACE " " "\\ " file "${file}")
      string(APPEND read " ${file}")
    endif()
  endforeach()
  cmake_path(GET list STEM LAST_ONLY stamp)
  scfa_write("${list}" CONTENT "${stamp}:${read}\n" WHY "the build asks again when one of them changes")
endfunction()

set(SCFA_PGO_WHILE_BUILDING ON) # a source that does not compile yet is left out
scfa_pgo_profile_of(profile "${BUILD}")
cmake_host_system_information(RESULT jobs QUERY NUMBER_OF_LOGICAL_CORES)
math(EXPR jobs "(${jobs} + 3) / 4") # beside the compilers of the build
scfa_pgo_share_of_today(share "${BUILD}" "${profile}")
if(share STREQUAL "")
  scfa_pgo_ask_share(share "${BUILD}" "${profile}" ${jobs})
endif()
_scfa_write_what_was_read("${READS}" "${profile}")
scfa_pgo_fault(fault "${profile}" "${share}")
if(fault)
  set(note "NOTE: The game's profile: ${fault}. It plays the same. To record a new profile: scfa profile")
  message(NOTICE "${note}")
  if(DEFINED ENV{GITHUB_ACTIONS}) # else it stands among thousands of lines
    message(NOTICE "::warning title=The game's profile::${note}")
  endif()
elseif(share STREQUAL "")
  message(NOTICE "NOTE: The game's profile: too few of the sources that show whether it fits compiled yet. To look again: "
    "cmake -DBUILD=${BUILD} -P cmake/options/pgo-share.cmake")
endif()
