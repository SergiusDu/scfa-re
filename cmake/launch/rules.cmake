include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Asks the rules of the build of this checkout: each configure, `scfa test dev scripts` and check-rules.cmake beside it.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
# BuildRules.TheSameEvaluatorRunsAnInputPolicy exercises the shared evaluator with a policy outside the build.
# BuildRules.InventoryDoesNotDependOnItsWorkers checks that parallel reading has the same inventory and verdict.
# BuildRules.ChangedUsesACompleteGeneration checks the incremental command and its recovery paths.
include("${CMAKE_CURRENT_LIST_DIR}/../cache/once/rules-program.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/git-variables.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../deps/cxx-library/of-this-computer.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/lock.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/exceptions-for-new-code.cmake")

function(scfa_host_rules out root toolchain)
  scfa_prepare_own_cxx_library("${toolchain}")
  scfa_wait_for_lock("${root}/build/architecture-guard.lock" "the rules of the build")
  scfa_rules_program(program "${root}" "${root}/build/architecture-guard" "${toolchain}")
  scfa_release_locks("${root}/build/architecture-guard.lock")
  set(${out} "${program}" PARENT_SCOPE)
endfunction()

# Sets <broken> to ON when a file breaks a rule, after the program has said which and why. It asks all files that git knows,
# and new ones that it does not ignore. <toolchain> as for scfa_rules_program.
function(scfa_ask_rules broken root toolchain with_owners)
  scfa_host_rules(program "${root}" "${toolchain}")
  set(SCFA_RULES_PROGRAM "${program}" PARENT_SCOPE)
  set(mode changed)
  if(SCFA_RULES_ALL)
    set(mode all)
  endif()
  set(options "")
  if(with_owners)
    list(APPEND options --target-owners)
  endif()
  if(ARGC EQUAL 5)
    list(APPEND options "--verify-page=${ARGV4}")
  endif()
  scfa_ask(said WHY "which files break a rule of the build" ENDS 0 1
    COMMAND git ls-files -z --cached --others --exclude-standard
    COMMAND "${program}" "${mode}" "${root}" ${options} WORKING_DIRECTORY "${root}")
  if(with_owners)
    string(REGEX MATCHALL "SCFA target owner [^\n]+" owners "${said}")
    list(TRANSFORM owners REPLACE "^SCFA target owner " "")
    set(SCFA_TARGET_OWNERS "${owners}" PARENT_SCOPE)
    string(REGEX REPLACE "\nSCFA target owner [^\n]+" "" said "${said}")
  endif()
  message("${said}")
  scfa_refuse_exceptions_for_new_code(new_code_excused "${root}" "${program}")
  set(${broken} OFF PARENT_SCOPE)
  if(new_code_excused OR NOT said_END EQUAL 0)
    set(${broken} ON PARENT_SCOPE)
  endif()
endfunction()

# For the start of a configure, before project(): the files that a build is described by keep their rules, or nothing is
# configured. CMake configures again only when one of the files that it read has changed, and a new source has to be named
# in one, so a build with no such change asks nothing. A file that nobody includes is found by check-rules.cmake.
function(scfa_judge_files)
  set(SCFA_TARGET_OWNERS "" PARENT_SCOPE)
  if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/.git")
    scfa_instead(WANTED "the rules of the build, asked of every file that git knows" TAKEN "the answer that they gave to its pull request"
      RIGHT_BECAUSE "a checkout without git is a copy of a commit, and the first job of each pull request asks them")
    return()
  endif()
  string(TIMESTAMP began "%s%f")
  scfa_own_toolchain(toolchain "${CMAKE_CURRENT_SOURCE_DIR}")
  scfa_ask_rules(broken "${CMAKE_CURRENT_SOURCE_DIR}" "${toolchain}" ON)
  set(SCFA_TARGET_OWNERS "${SCFA_TARGET_OWNERS}" PARENT_SCOPE)
  set(SCFA_RULES_PROGRAM "${SCFA_RULES_PROGRAM}" PARENT_SCOPE)
  string(TIMESTAMP ended "%s%f")
  if(broken)
    scfa_fault(files-judged FOUND "the files named above break a rule of the build"
      NEEDED "every file of the build keeps its rules before anything is configured"
      NEXT "Do what stands under each of them, then build again")
  endif()
  math(EXPR milliseconds "(${ended} - ${began}) / 1000")
  message(STATUS "The rules of the build took ${milliseconds} ms")
endfunction()
