# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Test the game's benchmark plan in a small checkout with a committed source tree.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#states-and-events
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")

cmake_path(SET root NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..")
file(COPY "${root}/cmake" "${root}/CMakePresets.json" "${root}/CMakeLists.txt" "${root}/scfa" "${root}/scfa.cmd"
  DESTINATION "${WORK}")
scfa_write("${WORK}/src/fixture.cpp" WHY "a game benchmark requires a source tree" CONTENT "int game_fixture() { return 0; }")
scfa_write("${WORK}/.gitignore" WHY "build products are separate from the source tree" CONTENT "/build/\n/tmp/\n")
scfa_run(WHY "create the benchmark fixture checkout" COMMAND git init --quiet WORKING_DIRECTORY "${WORK}")
scfa_run(WHY "stage only the files of the benchmark fixture" COMMAND git add . WORKING_DIRECTORY "${WORK}")
scfa_run(WHY "give the benchmark fixture a readable committed tree"
  COMMAND git -c user.name=fixture -c user.email=fixture@example.invalid -c commit.gpgsign=false
  -c "core.hooksPath=${WORK}/no-hooks" commit --quiet -m "Game benchmark fixture" WORKING_DIRECTORY "${WORK}")

foreach(mode IN ITEMS control option)
  set(question here --same)
  if(mode STREQUAL "option")
    set(question here --option optimize=-O2 --subject library)
  endif()
  scfa_ask(plan WHY "print the game benchmark commands without starting a build" ENDS 0
    COMMAND "${CMAKE_COMMAND}" -P cmake/launch/scfa.cmake -- --dry-run benchmark ${question}
    WORKING_DIRECTORY "${WORK}" ERROR_VARIABLE notes)
  if((NOT plan MATCHES "--build" AND NOT notes MATCHES "--build") OR EXISTS "${WORK}/build/benchmark")
    scfa_fault(benchmark-question FOUND "the ${mode} dry run did not describe both builds without creating them"
      NEEDED "a plan with a build command and no build directory" NEXT "Inspect the game benchmark dry-run path")
  endif()
endforeach()
message(NOTICE "Both dry-run modes planned the game builds without creating them.")
