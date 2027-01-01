# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# `scfa profile` keeps a profile only when its games counted the code that is there: a run from its start to its end, ones
# whose code changes on the way, and one more after a run that was stopped. The command's own file runs, with the real git
# on a small repository. Made up are the compiler, llvm-profdata and the game: a program is the text of its source, and its
# counts are lines. ctest runs it as `profile`:
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#
#   cmake -DWORK=<folder> -P tests/launch/profile.cmake
#
# GUARDED(speed): a kept profile has the counts of one state of the code, and each game once.
#   Why: counts of other code are left out by the compiler without a word, and the game is slower. The list beside the
#     profile would name a commit that nobody played.
#   Evidence: https://github.com/Draiget/scfa-re/blob/master/docs/reference/SWITCHES.md#your-own-profile
#   Guard: here. Each case that has to stop does so only by a check of cmake/launch/commands/profile.cmake.
#   To change it: a new way to mix two states of the code gets a case.
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)

cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH SOURCE)
cmake_path(GET SOURCE PARENT_PATH SOURCE)

# ---- One start of the command, with made-up programs ----
if(DEFINED CASE)
  set(SCFA_ROOT "${SOURCE}")
  set(SCFA_HOST test)
  set(SCFA_COMMAND scfa)
  set(SCFA_DRY_RUN OFF)
  set(SCFA_SHORT OFF)
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/steps.cmake")
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/change.cmake")
  include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/commands/profile.cmake")
  set(SCFA_ROOT "${TREE}")
  set(SCFA_HEADLESS headless)
  set(SCFA_PROFILE_GAMES 1 2)

  function(say)
    file(APPEND "${WORK}/${CASE}.txt" "${ARGV0}\n")
  endfunction()
  function(git)
    execute_process(COMMAND git -c user.name=test -c user.email=test@localhost -c commit.gpgsign=false ${ARGN}
      WORKING_DIRECTORY "${TREE}" OUTPUT_QUIET COMMAND_ERROR_IS_FATAL ANY)
  endfunction()
  function(scfa_exit status)
    cmake_language(EXIT "${status}")
  endfunction()
  function(scfa_replays_need folder version)
    set(${folder} "" PARENT_SCOPE)
    set(${version} "" PARENT_SCOPE)
  endfunction()
  function(scfa_build_folder profile out)
    set(${out} "build/${profile}" PARENT_SCOPE)
  endfunction()
  function(scfa_build_target profile target)
    file(READ "${TREE}/src/Game.cpp" program)
    string(STRIP "${program}" program)
    say("build ${profile}: ${program}")
    scfa_mark(failed "${TREE}/build/${profile}") # as configure does, or the command deletes nothing there
    file(WRITE "${TREE}/build/${profile}/headless" "${program}")
    if(CASE STREQUAL "edited-while-it-builds")
      file(WRITE "${TREE}/src/Game.cpp" "another game\n")
    endif()
  endfunction()
  function(play program what) # the game writes its counts where the command says
    string(REPLACE "%p" "${what}" counts "$ENV{LLVM_PROFILE_FILE}")
    string(REPLACE " " "-" counts "${counts}")
    file(WRITE "${counts}" "${what}\n")
  endfunction()
  function(scfa_try status program)
    set(${status} 1 PARENT_SCOPE)
    play("${program}" "start")
  endfunction()
  function(scfa_play_replays kind set game slots program options)
    say("game ${game}")
    if(CASE STREQUAL "stopped" AND game EQUAL 2)
      cmake_language(EXIT 130)
    elseif(CASE STREQUAL "edited" AND game EQUAL 1)
      file(WRITE "${TREE}/src/Game.cpp" "another game\n")
    elseif(CASE STREQUAL "another-commit" AND game EQUAL 1)
      file(WRITE "${TREE}/src/Game.cpp" "another game\n")
      git(commit -q -a --allow-empty -m "another game")
    elseif(CASE STREQUAL "a-new-file" AND game EQUAL 1)
      file(WRITE "${TREE}/src/New.cpp" "more\n")
    elseif(CASE STREQUAL "only-committed" AND game EQUAL 1)
      git(commit -q -a --allow-empty -m "what is built already")
    endif()
    play("${program}" "game ${game} ${options}")
  endfunction()
  function(_scfa_profile_tool out)
    set(${out} llvm-profdata PARENT_SCOPE)
  endfunction()
  function(scfa_run_shown hint program)
    set(words ${ARGN})
    if(program STREQUAL "llvm-profdata") # merge -sparse -o <new> <files>
      list(GET words 3 new)
      list(SUBLIST words 4 -1 files)
      set(all "")
      foreach(file IN LISTS files)
        file(READ "${TREE}/${file}" text)
        string(APPEND all "${text}")
      endforeach()
      file(WRITE "${TREE}/${new}" "${all}")
    elseif(words MATCHES "-DSTORE=([^;]*).*-DRAW=([^;]*)")
      file(COPY_FILE "${TREE}/${CMAKE_MATCH_2}" "${TREE}/${CMAKE_MATCH_1}")
    else()
      execute_process(COMMAND "${CMAKE_COMMAND}" ${words} WORKING_DIRECTORY "${TREE}" COMMAND_ERROR_IS_FATAL ANY)
    endif()
  endfunction()
  function(_scfa_profile_llvm_version out tool)
    set(${out} "LLVM version 1.2.3" PARENT_SCOPE)
  endfunction()
  function(scfa_jobs what out)
    set(${out} 1 PARENT_SCOPE)
  endfunction()
  function(scfa_profile_place)
    foreach(name IN LISTS ARGN)
      set(${name} test PARENT_SCOPE)
    endforeach()
  endfunction()
  function(scfa_profile_compiler out)
    set(${out} clang-1 PARENT_SCOPE)
  endfunction()
  function(scfa_pgo_matches out)
    file(READ "${WORK}/${CASE}.txt" did)
    if(CASE STREQUAL "edited-while-it-matches" AND did MATCHES "game 2") # the first time is before the games
      file(WRITE "${TREE}/src/Game.cpp" "another game\n")
    endif()
    set(${out} "7 src/Game.cpp" PARENT_SCOPE)
  endfunction()
  function(scfa_keep_profile folder)
    file(STRINGS "${folder}/headless.profdata" counts)
    file(STRINGS "${folder}/headless.matches" matches REGEX "^[^#]")
    list(LENGTH counts all)
    list(JOIN matches ", " matches)
    say("kept: ${all} counts, beside them ${matches}")
  endfunction()
  function(scfa_show_answer)
  endfunction()
  scfa_profile()
  return()
endif()

# ---- The starts, and what each has to leave ----
if("${WORK}" STREQUAL "" OR (EXISTS "${WORK}" AND NOT EXISTS "${WORK}/made-by-profile.cmake"))
  message(FATAL_ERROR "WORK has to name a folder that is not there yet, or one that this script made.")
endif()
file(REMOVE_RECURSE "${WORK}")
file(WRITE "${WORK}/made-by-profile.cmake" "")

# A checkout with one commit and an edit that is not committed.
function(checkout tree)
  file(WRITE "${tree}/src/Game.cpp" "a game\n")
  file(WRITE "${tree}/.gitignore" "/build/\n")
  foreach(words IN ITEMS "init;-q" "add;-A" "commit;-q;-m;a game")
    execute_process(COMMAND git -c user.name=test -c user.email=test@localhost -c commit.gpgsign=false ${words}
      WORKING_DIRECTORY "${tree}" COMMAND_ERROR_IS_FATAL ANY)
  endforeach()
  file(WRITE "${tree}/src/Game.cpp" "a better game\n")
endfunction()

# Starts the command as <case> in <tree> and stops when it ends otherwise than <status>, does other steps than <steps>, or
# does not say <words>.
function(start case tree status steps words)
  execute_process(COMMAND "${CMAKE_COMMAND}" "-DCASE=${case}" "-DWORK=${WORK}" "-DTREE=${tree}"
    -P "${CMAKE_CURRENT_LIST_DIR}/profile.cmake" WORKING_DIRECTORY "${SOURCE}"
    RESULT_VARIABLE ended OUTPUT_VARIABLE said ERROR_VARIABLE said)
  set(did "")
  if(EXISTS "${WORK}/${case}.txt")
    file(READ "${WORK}/${case}.txt" did)
  endif()
  string(REPLACE ";" "\n" steps "${steps}")
  if(NOT ended STREQUAL status OR NOT did STREQUAL "${steps}\n" OR NOT said MATCHES "${words}")
    message(FATAL_ERROR "${case} ended with ${ended}, wanted ${status}. It did:\n${did}wanted:\n${steps}\n"
      "It said, and `${words}` has to be in it:\n${said}")
  endif()
endfunction()

# The start without a game, and each of two games as a server and as a player.
set(build "build profile: a better game")
set(games "game 1;game 1;game 2;game 2")
set(kept "kept: 5 counts, beside them 7 src/Game.cpp")

checkout("${WORK}/tree")
start(whole "${WORK}/tree" 0 "${build};${games};${kept}" "")
start(stopped "${WORK}/tree" 130 "${build};game 1;game 1;game 2" "")
start(again "${WORK}/tree" 0 "${build};${games};${kept}" "") # nothing counts twice
start(only-committed "${WORK}/tree" 0 "${build};${games};${kept}" "")
start(edited-while-it-builds "${WORK}/tree" 1 "${build}" "nothing is stored: the code has changed")
foreach(case IN ITEMS edited another-commit a-new-file) # it ends behind that game, not hours later
  checkout("${WORK}/${case}")
  start(${case} "${WORK}/${case}" 1 "${build};game 1" "nothing is stored: the code has changed")
endforeach()
checkout("${WORK}/edited-while-it-matches")
start(edited-while-it-matches "${WORK}/edited-while-it-matches" 1 "${build};${games}" "nothing is stored: the code has changed")
message(STATUS "Right: a profile is kept only with the counts of one code")
