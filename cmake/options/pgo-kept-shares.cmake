include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/610
#
# The answers of cmake/options/pgo-share.cmake, kept in the build folder, pgo/shares.txt: the compiler is asked once for
# each profile and commit, as one look costs up to two minutes of a core.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#how-it-works

include("${CMAKE_CURRENT_LIST_DIR}/../base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/run.cmake")

# Sets <key> to what the answer depends on: the profile with its .matches, and the commit. An edit that is not committed
# yet changes a few functions, and to ask again after each one would cost seconds at every build. Without git, as in an
# unpacked archive, the profile alone decides: `scfa` configures again until an answer is kept.
function(scfa_pgo_question key profile)
  include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../base/git-variables.cmake")
  set(${key} "" PARENT_SCOPE)
  scfa_ask(commit WHY "which commit the kept answer is of" EACH_END_BECAUSE "without git the profile alone decides"
    COMMAND git rev-parse HEAD WORKING_DIRECTORY "${CMAKE_CURRENT_FUNCTION_LIST_DIR}" ERROR_QUIET)
  if(NOT commit_END STREQUAL "0")
    set(commit "none")
  endif()
  if(EXISTS "${profile}")
    file(SHA256 "${profile}" digest)
    scfa_pgo_recorded(then "${profile}")
    string(SHA256 digest "${digest}${then}")
    set(${key} "${digest} ${commit}" PARENT_SCOPE)
  endif()
endfunction()

# Sets <out> to how many of a hundred functions of <profile> the build in <build> found when it was last asked, and to
# "" when it was not asked for this commit.
function(scfa_pgo_known_share out build profile)
  set(${out} "" PARENT_SCOPE)
  scfa_pgo_question(key "${profile}")
  if(key AND EXISTS "${build}/pgo/shares.txt")
    file(STRINGS "${build}/pgo/shares.txt" lines REGEX "^${key} ")
    if(lines MATCHES " ([0-9]+)$")
      set(${out} "${CMAKE_MATCH_1}" PARENT_SCOPE)
    endif()
  endif()
endfunction()

# Sets <out> to what the build in <build> found of <profile> less than a day ago, at any commit, else to "". A profile
# ages over weeks, and the look costs up to two minutes of one core.
function(scfa_pgo_share_of_today out build profile)
  set(${out} "" PARENT_SCOPE)
  set(file "${build}/pgo/shares.txt")
  scfa_pgo_question(key "${profile}")
  if(key AND EXISTS "${file}")
    file(TIMESTAMP "${file}" then "%s" UTC)
    string(TIMESTAMP now "%s" UTC)
    math(EXPR age "${now} - ${then}")
    string(REGEX REPLACE " .*$" "" digest "${key}")
    file(STRINGS "${file}" lines REGEX "^${digest} ")
    if(age LESS 86400 AND lines MATCHES " ([0-9]+)$")
      set(${out} "${CMAKE_MATCH_1}" PARENT_SCOPE)
    endif()
  endif()
endfunction()

# Sets <out> to the number of scfa_pgo_share. It asks the compiler once for each commit. What a build found in only a part
# of the sources is not kept: `scfa` chooses the profile by it.
function(scfa_pgo_ask_share out build profile jobs)
  scfa_pgo_known_share(found "${build}" "${profile}")
  if(found STREQUAL "")
    scfa_pgo_share(found "${build}" "${profile}" "${jobs}")
    scfa_pgo_question(key "${profile}")
    if(key AND NOT found STREQUAL "" AND NOT (found_partial AND SCFA_PGO_WHILE_BUILDING))
      string(REGEX REPLACE " .*$" "" digest "${key}")
      set(file "${build}/pgo/shares.txt")
      set(lines "")
      if(EXISTS "${file}")
        file(STRINGS "${file}" lines)
        list(FILTER lines EXCLUDE REGEX "^${digest} ")
      endif()
      list(APPEND lines "${key} ${found}")
      list(JOIN lines "\n" lines)
      scfa_write("${file}" CONTENT "${lines}" WHY "the answer holds for this profile and commit, so nobody asks again")
    endif()
  endif()
  set(${out} "${found}" PARENT_SCOPE)
endfunction()
