include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Holds every list of exceptions against its state before the change, wherever the rules of the build are asked.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code
#
# GUARDED(behaviour): scfa_ask_rules calls this each time, and nothing turns it off.
#   Why: an agent gave its own new files rows in the lists for old code, and every check passed.
#   Guard: the rule exception-for-new-code refuses a checkout without this call.
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/delete.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/lock.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../cache/downloads.cmake")

# Sets <out> to ON when the rule stood in the rows of <commit> already, so that its lists have a state to be held against.
function(_scfa_rule_is_in out root commit)
  scfa_ask(rows WHY "whether ${commit} has the rule already" EACH_END_BECAUSE "a commit without the rows has no rule"
    COMMAND git show "${commit}:cmake/settings/rules.cmake" WORKING_DIRECTORY "${root}" ERROR_QUIET)
  set(${out} OFF PARENT_SCOPE)
  if(rows MATCHES "scfa_rule\\(exception-for-new-code ")
    set(${out} ON PARENT_SCOPE)
  endif()
endfunction()

function(_scfa_find_comparison_commit out answer root candidate)
  scfa_ask(found WHY "which commit the comparison revision names"
    EACH_END_BECAUSE "a missing revision is handled by the history check"
    COMMAND git rev-parse --verify "${candidate}^{commit}" WORKING_DIRECTORY "${root}" ERROR_VARIABLE diagnostic)
  if(NOT found_END EQUAL 0)
    set(found "")
  endif()
  string(STRIP "${diagnostic}" diagnostic)
  set(${out} "${found}" PARENT_SCOPE)
  set(${answer} "${diagnostic}" PARENT_SCOPE)
endfunction()

# Checkout uses origin on GitHub. Outside Actions, a branch can track a remote with another name.
function(_scfa_checkout_remote out answer root)
  set(remote origin)
  if(NOT DEFINED ENV{GITHUB_ACTIONS})
    set(tracked "")
    scfa_ask(branch WHY "which local branch is checked out" ENDS 0 1
      COMMAND git symbolic-ref --quiet --short HEAD WORKING_DIRECTORY "${root}")
    if(branch)
      scfa_ask(tracked WHY "which remote the checkout's branch tracks" ENDS 0 1
        COMMAND git config --get "branch.${branch}.remote" WORKING_DIRECTORY "${root}")
    endif()
    if(tracked)
      set(remote "${tracked}")
    else()
      scfa_ask(remotes WHY "which checkout remotes are configured" ENDS 0 COMMAND git remote WORKING_DIRECTORY "${root}")
      if(NOT remotes MATCHES "(^|\n)origin(\n|$)")
        if(remotes AND NOT remotes MATCHES "\n")
          set(remote "${remotes}")
        elseif(remotes)
          set(${out} "" PARENT_SCOPE)
          set(${answer} "git remote lists several remotes and the checkout has no tracking remote: ${remotes}" PARENT_SCOPE)
          return()
        endif()
      endif()
    endif()
  endif()
  scfa_ask(url WHY "whether the checkout remote is configured" EACH_END_BECAUSE "a missing remote cannot supply history"
    COMMAND git remote get-url -- "${remote}" WORKING_DIRECTORY "${root}" ERROR_VARIABLE diagnostic)
  if(NOT url_END EQUAL 0)
    set(remote "")
  endif()
  string(STRIP "${diagnostic}" diagnostic)
  set(${out} "${remote}" PARENT_SCOPE)
  set(${answer} "${diagnostic}" PARENT_SCOPE)
endfunction()

# One writer per Git common directory, including linked worktrees. Git takes its own shallow.lock within this lock.
function(_scfa_fetch_comparison_commit out answer root head candidate)
  scfa_ask(common WHY "where Git keeps the checkout's shared history" ENDS 0
    COMMAND git rev-parse --path-format=absolute --git-common-dir WORKING_DIRECTORY "${root}")
  set(lock "${common}/scfa-comparison-history.lock")
  scfa_wait_for_lock("${lock}" "fetching the architecture comparison history")
  _scfa_find_comparison_commit(before diagnostic "${root}" "${candidate}")
  if(NOT before)
    _scfa_checkout_remote(remote diagnostic "${root}")
    if(remote)
      scfa_deepen_checkout(fetched "${root}" "${remote}" "${head}")
      _scfa_find_comparison_commit(before diagnostic "${root}" "${candidate}")
      if(NOT before)
        set(diagnostic "git fetch from ${remote} ended with ${fetched}. ${fetched_diagnostic}\n${diagnostic}")
      endif()
    endif()
  endif()
  scfa_release_locks("${lock}")
  set(${out} "${before}" PARENT_SCOPE)
  set(${answer} "${diagnostic}" PARENT_SCOPE)
endfunction()

# The commit that brings this rule is part of the change, so its parent is the earliest comparison point used here.
function(_scfa_commit_before_change out root)
  set(candidate "HEAD^1")
  if(NOT DEFINED ENV{GITHUB_ACTIONS})
    scfa_ask(remotes WHY "which remote is upstream" ENDS 0 COMMAND git remote --verbose WORKING_DIRECTORY "${root}")
    set(master origin/master)
    if("\n${remotes}" MATCHES "\n([^\t\n]+)\t[^\n]*[/:]Draiget/scfa-re(\\.git)?/? \\(fetch\\)")
      set(master "${CMAKE_MATCH_1}/master")
    endif()
    scfa_ask(available WHY "whether ${master} is available locally" ENDS 0 1
      COMMAND git show-ref --verify --quiet "refs/remotes/${master}" WORKING_DIRECTORY "${root}")
    if(available_END EQUAL 0)
      scfa_ask(candidate WHY "where the change left upstream's master" ENDS 0 1
        COMMAND git merge-base "${master}" HEAD WORKING_DIRECTORY "${root}" OUTPUT_STRIP_TRAILING_WHITESPACE)
    else()
      set(candidate "")
    endif()
  endif()
  scfa_ask(head WHY "which commit is checked out" ENDS 0
    COMMAND git rev-parse HEAD WORKING_DIRECTORY "${root}" OUTPUT_STRIP_TRAILING_WHITESPACE)
  if(candidate STREQUAL head)
    set(candidate "HEAD^1")
  endif()
  if(candidate)
    _scfa_rule_is_in(there "${root}" "${candidate}")
    if(there)
      set(${out} "${candidate}" PARENT_SCOPE)
      return()
    endif()
  endif()
  scfa_ask(shallow WHY "whether Git has only part of the checkout's history" ENDS 0
    COMMAND git rev-parse --is-shallow-repository WORKING_DIRECTORY "${root}")
  if(shallow STREQUAL "true" AND (NOT candidate OR candidate STREQUAL "HEAD^1"))
    # At a shallow boundary git log can report the rule as added just because it cannot see the parent.
    set(candidate "${head}^1")
  else()
    scfa_ask(brought WHY "which commit brought the rule" ENDS 0 COMMAND git log --format=%H --reverse
      "-Sscfa_rule(exception-for-new-code " HEAD -- cmake/settings/rules.cmake WORKING_DIRECTORY "${root}")
    string(REGEX MATCH "^[0-9a-f]+" brought "${brought}")
    if(brought)
      set(candidate "${brought}^1")
    elseif(NOT candidate)
      set(candidate "HEAD^1")
    endif()
  endif()
  _scfa_find_comparison_commit(before diagnostic "${root}" "${candidate}")
  if(NOT before AND shallow STREQUAL "true")
    _scfa_fetch_comparison_commit(before diagnostic "${root}" "${head}" "${candidate}")
  endif()
  if(NOT before OR before STREQUAL head)
    scfa_fault(exception-for-new-code
      FOUND "the commit before the change (${candidate}) is missing. Git answered: ${diagnostic}"
      NEEDED "the tree before the change to compare every allowance"
      NEXT "Make the comparison commit available from the checkout's remote or use a checkout with that history already present")
  endif()
  set(${out} "${before}" PARENT_SCOPE)
endfunction()

# Sets <broken> to ON when a list of exceptions in the checkout <root> allows new code something, and says what. <program> is
# that of the rules.
function(scfa_refuse_exceptions_for_new_code broken root program)
  _scfa_commit_before_change(before "${root}")
  set(folder "${root}/build/architecture-guard")
  string(RANDOM LENGTH 12 letters) # two configures of one checkout can ask at once
  set(change "${folder}/change-${letters}.diff")
  file(MAKE_DIRECTORY "${folder}")
  scfa_run(WHY "what changed since ${before}" COMMAND git -c core.quotePath=false diff --no-ext-diff --no-textconv
    --no-color --submodule=short --src-prefix=a/ --dst-prefix=b/ --find-renames --unified=0 --inter-hunk-context=0
    "--output=${change}" "${before}" -- WORKING_DIRECTORY "${root}")
  scfa_ask(said WHY "whether an exception is for new code" ENDS 0 1 2
    COMMAND git ls-files -z -t --cached --others --exclude-standard
    COMMAND "${program}" exceptions "${root}" "--change=${change}" WORKING_DIRECTORY "${root}" ERROR_VARIABLE diagnostic)
  scfa_made("${change}")
  scfa_delete_made(kept "${folder}" "${change}")
  set(${broken} OFF PARENT_SCOPE)
  if(NOT said_END EQUAL 0)
    message("${said}${diagnostic}")
    set(${broken} ON PARENT_SCOPE)
  endif()
endfunction()
