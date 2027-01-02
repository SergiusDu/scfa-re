# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# .github/scripts/raise-tools.sh and .github/scripts/tool-updates-report.sh with the real git against a bare
# repository of its own in WORK, and only gh imitated: the remote is reached as https://github.com/One/checkout.git
# through GIT_CONFIG_GLOBAL (url.<bare>.insteadOf, in the state folder of each case), and a pre-receive hook in the
# bare repository prints GitHub's refusal lines and refuses the push.
#
# The two refusal literals are GitHub's own words, quoted in the issue
# https://github.com/Draiget/scfa-re/issues/1446
# from its runs:
# https://github.com/Draiget/scfa-re/actions/runs/52433947695
#   "Cannot create ref due to creations being restricted" (the ruleset), and
# https://github.com/Draiget/scfa-re/actions/runs/52885717066
#   "refusing to allow a GitHub App to create or update workflow .github/workflows/asan.yml without workflows permission"
# (the workflow file, in backticks there). The hook prints the whole answer of those runs, line by line;
# git puts its "remote: " before each.
#
# Cases, each set up alone and judged alone (a failure in one never hides the next): that ruleset and that workflow
# file and both together (refused-..., green); GH013 alone and a known refusal beside an unknown one (red, no word,
# GitHub's text kept); another refusal (red, no word); a master that moved on (the pushed commit stands on the
# newest master and carries its workflow file); a master that held a row since the look (not raised, red by the
# raise's own judgment) and one that took the row already (nothing); rows that stand already on the branch (the
# branch does not move, though a difference in any other file pushes); gh refusing the pull request with the one
# known sentence (ready) and with another error (red); an open pull request (edited, not created); nothing to raise
# (nothing); both legs, FREE and PROOF. The report script is then run with the words of the raise, and its lines
# are read back: which refusal, each cure, a ready branch, and a leg that failed - never "nothing" for it.
# ctest runs it as `launch_raise_tools`, chosen with the other launch tests (check-files.yml runs -R "^launch_"):
#
#   cmake -DWORK=<a folder of its own> [-DRAISE_SCRIPT=<script>] [-DREPORT_SCRIPT=<script>] -P tests/launch/raise-tools-test.cmake
#
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#
# RAISE_SCRIPT and REPORT_SCRIPT default to the two scripts of this checkout; with the script of master there,
# this test is red. It needs bash and git, as the scripts themselves do (on Windows: the bash of Git, found by
# path). Without bash it fails, on every system alike, never skipped.
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")

if(NOT IS_ABSOLUTE "${WORK}")
  scfa_fault(test-inputs FOUND "Give WORK the full path of a folder for the raise-tools test"
    NEEDED "WORK as the full path of a folder"
    NEXT "Say -DWORK with the full path of a folder of its own")
endif()
scfa_mark(mark_failed "${WORK}")
if(mark_failed)
  scfa_fault(file-stays FOUND "${WORK} could not be marked: ${mark_failed}"
    NEEDED "a folder that the next run may delete from"
    NEXT "Look whether the folder of the test can be written to")
endif()
cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH SOURCE)
cmake_path(GET SOURCE PARENT_PATH SOURCE)
if(NOT DEFINED RAISE_SCRIPT OR RAISE_SCRIPT STREQUAL "")
  set(RAISE_SCRIPT "${SOURCE}/.github/scripts/raise-tools.sh")
endif()
cmake_path(ABSOLUTE_PATH RAISE_SCRIPT NORMALIZE)
if(NOT EXISTS "${RAISE_SCRIPT}")
  scfa_fault(test-inputs FOUND "There is no script ${RAISE_SCRIPT} for the raise-tools test"
    NEEDED "the raise script of this checkout"
    NEXT "Name the raise script that the test has to run")
endif()
if(NOT DEFINED REPORT_SCRIPT OR REPORT_SCRIPT STREQUAL "")
  set(REPORT_SCRIPT "${SOURCE}/.github/scripts/tool-updates-report.sh")
endif()
cmake_path(ABSOLUTE_PATH REPORT_SCRIPT NORMALIZE)
if(NOT EXISTS "${REPORT_SCRIPT}")
  scfa_fault(test-inputs FOUND "There is no script ${REPORT_SCRIPT} for the raise-tools test"
    NEEDED "the report script of this checkout"
    NEXT "Name the report script that the test has to run")
endif()
find_program(BASH bash OPTIONAL)
if(NOT BASH)
  set(_git_bash_paths "C:/Program Files/Git/bin" "C:/Program Files (x86)/Git/bin")
  if(DEFINED ENV{ProgramFiles})
    list(APPEND _git_bash_paths "$ENV{ProgramFiles}/Git/bin")
  endif()
  find_program(BASH NAMES bash.exe bash PATHS ${_git_bash_paths} NO_DEFAULT_PATH OPTIONAL)
endif()
if(NOT BASH)
  scfa_fault(test-inputs FOUND "The raise-tools test needs bash (on Windows: the bash of Git in PATH or under Program Files), and there is none here: .github/scripts/raise-tools.sh cannot run"
    NEEDED "bash, the bash of Git on Windows"
    NEXT "Put bash on PATH, or Git under Program Files on Windows")
endif()
find_program(RAISE_TOOLS_GIT git OPTIONAL)
if(NOT RAISE_TOOLS_GIT)
  scfa_fault(test-inputs FOUND "The raise-tools test needs git, and PATH has none"
    NEEDED "git on PATH"
    NEXT "Put git on PATH")
endif()
if(CMAKE_HOST_WIN32)
  set(path_sep ";")
else()
  set(path_sep ":")
endif()

# Only gh is imitated. State in $FAKE_STATE: gh-mode (ok, refuse-pr with the one known sentence, or pr-other),
# pull-number and issue-number when an open pull request or issue stands.
set(bin "${WORK}/bin")
file(MAKE_DIRECTORY "${bin}")
scfa_write("${bin}/gh" WHY "the stand-in for gh that the raise script talks to" CONTENT [=[#!/usr/bin/env bash
printf '%s\n' "$*" >> "$FAKE_STATE/gh-calls.log"
mode=$(cat "$FAKE_STATE/gh-mode" 2> /dev/null || echo ok)
case "${1-} ${2-}" in
  'pr list')
    if [[ $* == *"--state all"* ]]; then
      :
    elif [[ -f $FAKE_STATE/pull-number ]]; then
      cat "$FAKE_STATE/pull-number"
    fi
    ;;
  'pr create')
    if [[ $mode == refuse-pr ]]; then
      echo "GraphQL: GitHub Actions is not permitted to create or approve pull requests." >&2
      exit 1
    elif [[ $mode == pr-other ]]; then
      echo "some other refusal of GitHub" >&2
      exit 1
    fi
    echo "https://github.com/One/checkout/pull/1"
    ;;
  'pr view') echo "the former body" ;;
  'pr edit'|'pr close') ;;
  'issue list')
    if [[ -f $FAKE_STATE/issue-number ]]; then
      cat "$FAKE_STATE/issue-number"
    fi
    ;;
  'issue create'|'issue edit'|'issue close') ;;
  *) printf 'fake gh does not know: %s\n' "$*" >&2; exit 1 ;;
esac
]=])
file(CHMOD "${bin}/gh" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)

string(REPEAT "1" 64 digest)
set(tools_text "\nscfa_tool(ALL cmake RELEASE ${CMAKE_MINIMUM_REQUIRED_VERSION}\n  FREE \"builds or checks, and is in nothing that a player gets\"\n  NEWEST github:Kitware/CMake\n  URL any https://example.org/cmake-<release>.tar.gz\n  SHA256 any ${digest})\n\nscfa_library(first RELEASE 1.0\n  FREE \"drawing alone\"\n  NEWEST github:One/first\n  URL any https://github.com/One/first/releases/download/v<release>/first-<release>.tar.gz\n  SHA256 any ${digest})\n\nscfa_library(second RELEASE 1.0\n  PROOF \"recorded games\"\n  NEWEST github:One/second\n  URL any https://github.com/One/second/releases/download/v<release>/second-<release>.tar.gz\n  SHA256 any ${digest})\n")
set(raise_free "LIBRARY first RELEASE 2.0")
set(raise_proof "LIBRARY second RELEASE 2.0")

# A git command in dir, which has to stand; anything else stops the test at once, with git's own words.
function(git_ok dir)
  scfa_ask(out WHY "what git says in the folder of the case"
    EACH_END_BECAUSE "a git command that does not stand is told below with its words"
    COMMAND "${RAISE_TOOLS_GIT}" ${ARGN} WORKING_DIRECTORY "${dir}" ERROR_VARIABLE err)
  if(NOT out_END EQUAL 0)
    scfa_fault(program-end FOUND "git ${ARGN} in ${dir} ended with ${out_END}: ${out} ${err}"
      NEEDED "the git command standing in the folder of the case"
      NEXT "Cure what git says")
  endif()
endfunction()

# Sets up one case in WORK/<name>: a bare remote.git (the remote), a seed that pushes master to it, and a checkout
# cloned from it before anything moves on. The pre-receive hook reads push-mode in the bare repository: ok lets the
# push through, every other mode prints a refusal and stops it. Sets case_dir, state, bare, seed and checkout.
function(setup_case case_name)
  set(case_dir "${WORK}/${case_name}")
  set(state "${case_dir}/state")
  set(bare "${case_dir}/remote.git")
  set(seed "${case_dir}/seed")
  set(checkout "${case_dir}/checkout")
  scfa_delete("${case_dir}" IN "${WORK}" WHY "a case of an earlier run would count for this one")
  file(MAKE_DIRECTORY "${state}" "${seed}/cmake/settings" "${seed}/.github/workflows")
  scfa_ask(out WHY "what git says of the bare repository of the case"
    EACH_END_BECAUSE "a bare repository that git does not make is told below with its words"
    COMMAND "${RAISE_TOOLS_GIT}" init --bare --quiet --initial-branch=master "${bare}" ERROR_VARIABLE err)
  if(NOT out_END EQUAL 0)
    scfa_fault(program-end FOUND "git init --bare ${bare} ended with ${out_END}: ${out} ${err}"
      NEEDED "the bare repository of the case made"
      NEXT "Cure what git says")
  endif()
  scfa_write("${bare}/hooks/pre-receive" WHY "the hook that refuses a push as GitHub does" CONTENT [=[#!/bin/sh
mode=$(cat "$GIT_DIR/push-mode" 2> /dev/null || cat push-mode 2> /dev/null || echo ok)
header() {
  printf '%s\n' \
    'error: GH013: Repository rule violations found for refs/heads/bot/tools-free.' \
    'Review all repository rules at https://github.com/Draiget/scfa-re/rules?ref=refs%2Fheads%2Fbot%2Ftools-free' \
    '' >&2
}
ruleset() {
  printf '%s\n' '- Cannot create ref due to creations being restricted.' '' >&2
}
workflow() {
  printf '%s\n' \
    '- refusing to allow a GitHub App to create or update workflow `.github/workflows/asan.yml` without `workflows` permission' \
    '' >&2
}
case "$mode" in
  ok) exit 0 ;;
  ruleset) header; ruleset ;;
  workflow) header; workflow ;;
  both) header; ruleset; workflow ;;
  gh013) header ;;
  mixed)
    header
    ruleset
    printf '%s\n' '- Some other refusal of GitHub.' >&2
    ;;
  *)
    printf '%s\n' \
      'error: an answer this script does not know' >&2
    ;;
esac
exit 1
]=])
  file(CHMOD "${bare}/hooks/pre-receive" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
  scfa_write("${bare}/push-mode" WHY "the mode that lets the push through" CONTENT "ok\n")
  scfa_ask(out WHY "what git says of the seed of the case"
    EACH_END_BECAUSE "a seed that git does not make is told below with its words"
    COMMAND "${RAISE_TOOLS_GIT}" init --quiet --initial-branch=master "${seed}" ERROR_VARIABLE err)
  if(NOT out_END EQUAL 0)
    scfa_fault(program-end FOUND "git init ${seed} ended with ${out_END}: ${out} ${err}"
      NEEDED "the seed of the case made"
      NEXT "Cure what git says")
  endif()
  git_ok("${seed}" config user.name "raise-tools test")
  git_ok("${seed}" config user.email "raise-tools-test@example.org")
  file(COPY "${SOURCE}/cmake/base" DESTINATION "${seed}/cmake") # the raise script, with what it includes
  scfa_write("${seed}/cmake/settings/tools.cmake" WHY "the rows of the seed that the raise script reads" CONTENT "${tools_text}")
  scfa_write("${seed}/.github/workflows/asan.yml" WHY "the workflow file of the seed" CONTENT "name: asan-old\n")
  git_ok("${seed}" add -A)
  git_ok("${seed}" commit --quiet -m "the base of the test")
  git_ok("${seed}" push --quiet "${bare}" HEAD:refs/heads/master)
  scfa_ask(out WHY "what git says of the copy of the bare repository"
    EACH_END_BECAUSE "a copy that git does not make is told below with its words"
    COMMAND "${RAISE_TOOLS_GIT}" clone --quiet "${bare}" "${checkout}" ERROR_VARIABLE err)
  if(NOT out_END EQUAL 0)
    scfa_fault(program-end FOUND "No copy of the test's own repository ${bare}: ${out_END}: ${out} ${err}"
      NEEDED "a checkout cloned from the bare repository of the case"
      NEXT "Cure what git says")
  endif()
  file(TO_CMAKE_PATH "${bare}" bare_cmake)
  scfa_write("${state}/gitconfig" WHY "the remote that the raise script reaches as the server of the test"
    CONTENT "[url \"${bare_cmake}\"]\n\tinsteadOf = https://github.com/One/checkout.git\n")
  scfa_write("${state}/gh-mode" WHY "the mode that lets the stand-in for gh answer" CONTENT "ok\n")
  set(case_dir "${case_dir}" PARENT_SCOPE)
  set(state "${state}" PARENT_SCOPE)
  set(bare "${bare}" PARENT_SCOPE)
  set(seed "${seed}" PARENT_SCOPE)
  set(checkout "${checkout}" PARENT_SCOPE)
endfunction()

include("${CMAKE_CURRENT_LIST_DIR}/raise-tools-running.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/raise-tools-cases.cmake")

raise_case_ruleset()
raise_case_workflow()
raise_case_both()
raise_case_gh013()
raise_case_mixed()
raise_case_unknown()
raise_case_ruleset_proof()
raise_case_moved()
raise_case_accepted()
raise_case_accepted_proof()
raise_case_already()
raise_case_already_elsewhere()
raise_case_already_ready()
raise_case_ready()
raise_case_pr_other()
raise_case_existing_pr()
raise_case_nothing()
raise_case_held()
raise_case_taken()
raise_case_report_refused()
raise_case_report_failed()
raise_case_report_ready()

get_property(wrong_lines GLOBAL PROPERTY SCFA_WRONG_LINES)
list(LENGTH wrong_lines wrong_count)
if(wrong_count)
  scfa_fault(program-end FOUND "${wrong_count} of the lines above are wrong" NEEDED "every case holds"
    NEXT "Cure the case that is wrong: the nightly raise of versions would go out wrong, or nobody would be told")
endif()
message("raise_tools: all cases hold")
