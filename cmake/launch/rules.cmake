include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Asks the rules of the build of this checkout: each configure, `scfa test dev scripts` and check-rules.cmake beside it.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
include("${CMAKE_CURRENT_LIST_DIR}/../cache/once/rules-program.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/git-variables.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/lock.cmake")

# Sets <broken> to ON when a file breaks a rule, after the program has said which and why. It asks all files that git knows,
# and new ones that it does not ignore. <toolchain> as for scfa_rules_program.
function(scfa_ask_rules broken root toolchain)
  scfa_wait_for_lock("${root}/build/rules-tool.lock" "the rules of the build")
  scfa_rules_program(program "${root}" "${root}/build/rules-tool" "${toolchain}")
  scfa_release_locks("${root}/build/rules-tool.lock")
  scfa_ask(said WHY "which files break a rule of the build" ENDS 0 1
    COMMAND git -c core.quotePath=false ls-files --cached --others --exclude-standard
    COMMAND "${program}" "${root}" WORKING_DIRECTORY "${root}")
  message("${said}")
  set(${broken} OFF PARENT_SCOPE)
  if(NOT said_END EQUAL 0)
    set(${broken} ON PARENT_SCOPE)
  endif()
endfunction()

# For the start of a configure, before project(): the files that a build is described by keep their rules, or nothing is
# configured. CMake configures again only when one of the files that it read has changed, and a new source has to be named
# in one, so a build with no such change asks nothing. A file that nobody includes is found by check-rules.cmake.
function(scfa_judge_files)
  if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/.git")
    scfa_instead(WANTED "the rules of the build, asked of every file that git knows" TAKEN "the answer that they gave to its pull request"
      RIGHT_BECAUSE "a checkout without git is a copy of a commit, and the first job of each pull request asks them")
    return()
  endif()
  string(TIMESTAMP began "%s%f")
  scfa_own_toolchain(toolchain "${CMAKE_CURRENT_SOURCE_DIR}")
  scfa_ask_rules(broken "${CMAKE_CURRENT_SOURCE_DIR}" "${toolchain}")
  string(TIMESTAMP ended "%s%f")
  if(broken)
    scfa_fault(files-judged FOUND "the files named above break a rule of the build"
      NEEDED "every file of the build keeps its rules before anything is configured"
      NEXT "Do what stands under each of them, then build again")
  endif()
  math(EXPR milliseconds "(${ended} - ${began}) / 1000")
  message(STATUS "The rules of the build took ${milliseconds} ms")
endfunction()
