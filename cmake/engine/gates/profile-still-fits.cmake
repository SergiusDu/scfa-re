include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1070
#
# Says while the game is built when its stored profile no longer fits the code. It stops nothing: `scfa package`, which
# makes what people download, stops by itself.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
include("${CMAKE_CURRENT_LIST_DIR}/../../base/marks/target.cmake")

# It compiles one source in 64 a second time, so only the <programs> that players and servers run wait for it, and the
# tests that start one of them.
function(scfa_add_profile_still_fits)
  if(NOT SCFA_PGO_PROFILE_USED)
    return()
  endif()
  set(stamp "${PROJECT_BINARY_DIR}/profile-checked.stamp")
  # It reads the profile's .matches and git's list of what was checked out too, so that new commits are looked at.
  scfa_step(profile_still_fits DOES "Checking whether the game's profile still fits the code"
    BECAUSE "a build with an old profile plays the same and takes more time, and nothing else tells"
    IN "${PROJECT_SOURCE_DIR}/cmake/engine/gates/ask-whether-profile-fits.cmake"
      "${PROJECT_SOURCE_DIR}/cmake/options/pgo-share.cmake" "${PROJECT_SOURCE_DIR}/cmake/options/pgo-kept-shares.cmake"
      "${SCFA_PGO_PROFILE_STORED}" "${PROJECT_BINARY_DIR}/compile_commands.json" OUT "${stamp}"
    READS "${stamp}.d"
    COMMAND "${CMAKE_COMMAND}" "-DBUILD=${PROJECT_BINARY_DIR}" "-DREADS=${stamp}.d"
      -P "${PROJECT_SOURCE_DIR}/cmake/engine/gates/ask-whether-profile-fits.cmake"
    COMMAND "${CMAKE_COMMAND}" -E touch "${stamp}")
  foreach(program IN LISTS ARGN)
    if(TARGET ${program})
      add_dependencies(${program} profile_still_fits)
    endif()
  endforeach()
endfunction()
