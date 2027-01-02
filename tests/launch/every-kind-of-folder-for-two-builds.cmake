# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Gives `scfa benchmark` each kind of folder to leave two builds in, in a made-up checkout below WORK, and prints for each
# `<kind>: refused` or `<kind>: accepted`, and where a path with a link leads. BuildRules.cpp knows the right ones.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#states-and-events
#
#   cmake -DWORK=<folder> -P tests/launch/every-kind-of-folder-for-two-builds.cmake
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/benchmark/folder-for-two-builds.cmake")

file(REAL_PATH "${WORK}" WORK)
file(MAKE_DIRECTORY "${WORK}/checkout/tmp/benchmark" "${WORK}/disk/builds" "${WORK}/used/older pair" "${WORK}/a star*" "${WORK}/empty")
file(TOUCH "${WORK}/a star*/result.txt")
if(NOT EXISTS "${WORK}/checkout/build")
  file(CREATE_LINK "${WORK}/disk/builds" "${WORK}/checkout/build" SYMBOLIC)
endif()

function(_scfa_trial_folder kind given)
  scfa_whole_path_of_folder(folder fault "${given}" "${WORK}/checkout")
  if(NOT fault)
    scfa_fault_of_folder_for_two_builds(fault "${folder}" "${WORK}/checkout")
  endif()
  set(answer accepted)
  if(fault)
    set(answer refused)
  endif()
  message("${kind}: ${answer}")
endfunction()

if(SECOND) # another process, while the first one has the folder
  scfa_keep_folder_for_two_builds(fault "${WORK}/empty" "the second command")
  if(fault)
    message("one that another command has just taken: refused")
  endif()
  return()
endif()
_scfa_trial_folder("a new one" "${WORK}/new")
_scfa_trial_folder("a new one with a slash behind it" "${WORK}/new/")
_scfa_trial_folder("an empty one" "${WORK}/empty")
_scfa_trial_folder("one of its own among the results" tmp/benchmark/mine)
_scfa_trial_folder("an older pair" "${WORK}/used")
_scfa_trial_folder("an older result below a star" "${WORK}/a star*")
_scfa_trial_folder("the builds" build/benchmark/export)
_scfa_trial_folder("the builds behind their link" "${WORK}/disk/builds/benchmark/export")
_scfa_trial_folder("the played games" tmp/replays/benchmark-baseline/results/export)
_scfa_trial_folder("the scratch of the sheet" tmp/benchmark/scratch/sheet/export)
_scfa_trial_folder("the frozen checkout" tmp/benchmark/scratch/checkout/export)
_scfa_trial_folder("the scratch in capitals" tmp/benchmark/SCRATCH/export)
_scfa_trial_folder("all results" tmp/benchmark)
_scfa_trial_folder("a bracket" "${WORK}/a [1]")
_scfa_trial_folder("a semicolon" "${WORK}/a;b")
scfa_keep_folder_for_two_builds(fault "${WORK}/empty" "the first command")
scfa_run(WHY "another process asks for the folder that this one has" COMMAND "${CMAKE_COMMAND}" "-DWORK=${WORK}" -DSECOND=ON
  -P "${CMAKE_CURRENT_LIST_DIR}/every-kind-of-folder-for-two-builds.cmake")
scfa_write("${WORK}/ended/being-made.lock" CONTENT "" WHY "a command that was refused leaves its lock")
_scfa_trial_folder("one that a refused command had" "${WORK}/ended")
scfa_whole_path_of_folder(folder fault build/../export "${WORK}/checkout")
if(folder STREQUAL "${WORK}/disk/export")
  message("above a link: as the system")
endif()
