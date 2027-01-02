include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Runs the real raise and report scripts in a case and judges what they said and made.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks

# Says a wrong line. The count is of the whole run: a variable would end with the function that a case stands in.
# The script that starts the cases judges the count at its end.
function(wrong text)
  message("WRONG: ${text}")
  set_property(GLOBAL APPEND PROPERTY SCFA_WRONG_LINES one)
endfunction()

# Runs the real raise script in the checkout of the case, against its bare remote as https://github.com/One/checkout.git,
# for one leg: raises for kind on branch, told as outcome_name. Sets rc, out, err and outcome_name.
function(run_case raises kind branch outcome_name)
  set(ENV{PATH} "${bin}${path_sep}$ENV{PATH}")
  set(ENV{FAKE_STATE} "${state}")
  set(ENV{RAISES} "${raises}")
  set(ENV{ANSWERS} "success")
  set(ENV{KIND} "${kind}")
  set(ENV{BRANCH} "${branch}")
  set(ENV{TITLE} "build(deps): raise tools in the test")
  set(ENV{GITHUB_REPOSITORY} "One/checkout")
  set(ENV{GH_TOKEN} "fake")
  set(ENV{OUTCOME} "${outcome_name}")
  set(ENV{GITHUB_OUTPUT} "${state}/github-output.txt")
  set(ENV{GIT_CONFIG_GLOBAL} "${state}/gitconfig")
  set(ENV{GIT_CONFIG_NOSYSTEM} "1")
  scfa_delete("${state}/github-output.txt" IN "${WORK}" WHY "a word of an earlier case would count for this one")
  scfa_ask(out WHY "what the raise script says in the checkout of the case"
    EACH_END_BECAUSE "the callers look at the status and at what was said"
    COMMAND "${BASH}" "${RAISE_SCRIPT}" WORKING_DIRECTORY "${checkout}" ERROR_VARIABLE err)
  set(rc "${out_END}")
  set(rc "${rc}" PARENT_SCOPE)
  set(out "${out}" PARENT_SCOPE)
  set(err "${err}" PARENT_SCOPE)
  set(outcome_name "${outcome_name}" PARENT_SCOPE)
endfunction()

# Runs the real report script with the words of the two legs and the result of their job. Sets rc, out, err, and
# <outvar> to the report it wrote ("" when it wrote none).
function(run_report free proof result outvar)
  set(ENV{PATH} "${bin}${path_sep}$ENV{PATH}")
  set(ENV{FAKE_STATE} "${state}")
  set(ENV{GH_TOKEN} "fake")
  set(ENV{GH_REPO} "One/checkout")
  set(ENV{TOOL_ISSUE_TITLE} "Build: newer releases of the tools are out")
  set(ENV{RUNNER_TEMP} "${state}/runner")
  set(ENV{GITHUB_SERVER_URL} "https://github.com")
  set(ENV{GITHUB_RUN_ID} "1")
  set(ENV{REPORT} " ") # one blank: an empty value would take REPORT out of the environment altogether
  set(ENV{LOOKED} "success")
  set(ENV{WHOLE} "yes")
  set(ENV{FREE} "${free}")
  set(ENV{PROOF} "${proof}")
  set(ENV{RAISE_RESULT} "${result}")
  file(MAKE_DIRECTORY "${state}/runner")
  scfa_delete("${state}/runner/report.md" IN "${WORK}" WHY "a report of an earlier case would count for this one")
  scfa_delete("${state}/gh-calls.log" IN "${WORK}" WHY "calls of an earlier case would count for this one")
  scfa_ask(out WHY "what the report script says in the checkout of the case"
    EACH_END_BECAUSE "the callers look at the status and at what was said"
    COMMAND "${BASH}" "${REPORT_SCRIPT}" WORKING_DIRECTORY "${checkout}" ERROR_VARIABLE err)
  set(rc "${out_END}")
  set(rc "${rc}" PARENT_SCOPE)
  set(out "${out}" PARENT_SCOPE)
  set(err "${err}" PARENT_SCOPE)
  set(text "")
  if(EXISTS "${state}/runner/report.md")
    file(READ "${state}/runner/report.md" text)
  endif()
  set(${outvar} "${text}" PARENT_SCOPE)
endfunction()

# One judged case: a failure is noted and the test goes on to the next case, never hidden by this one.
function(expect_word label wanted)
  if(NOT EXISTS "${state}/github-output.txt")
    wrong("${label}: the script told no word. Exit ${rc}, output: ${out} ${err}")
    return()
  endif()
  file(READ "${state}/github-output.txt" got)
  string(STRIP "${got}" got)
  if(NOT got STREQUAL "${outcome_name}=${wanted}")
    wrong("${label}: the word is \"${got}\", not \"${outcome_name}=${wanted}\". Exit ${rc}, output: ${out} ${err}")
  endif()
endfunction()

function(expect_no_word label)
  if(EXISTS "${state}/github-output.txt")
    file(READ "${state}/github-output.txt" got)
    if(got MATCHES "${outcome_name}=")
      wrong("${label}: a failure told a word: ${got}")
    endif()
  endif()
endfunction()

function(expect_has label text part)
  string(FIND "${text}" "${part}" at)
  if(at EQUAL -1)
    wrong("${label}: no \"${part}\" in:\n${text}")
  endif()
endfunction()

function(expect_lacks label text part)
  string(FIND "${text}" "${part}" at)
  if(NOT at EQUAL -1)
    wrong("${label}: still has \"${part}\" in:\n${text}")
  endif()
endfunction()

function(expect_green label)
  if(NOT rc EQUAL 0)
    wrong("${label}: the script ended with ${rc}, not green: ${out} ${err}")
  endif()
endfunction()

function(expect_red label)
  if(rc EQUAL 0)
    wrong("${label}: the script went through as green")
  endif()
endfunction()

# The tip of refs/heads/<ref> in the bare remote of the case, or "" when there is none.
function(branch_tip out ref)
  scfa_ask(tip WHY "the tip of the branch in the bare remote of the case"
    EACH_END_BECAUSE "an empty tip says that there is no such branch"
    COMMAND "${RAISE_TOOLS_GIT}" "--git-dir=${bare}" rev-parse --verify --quiet "refs/heads/${ref}")
  string(STRIP "${tip}" tip)
  if(NOT tip_END EQUAL 0)
    set(tip "")
  endif()
  set(${out} "${tip}" PARENT_SCOPE)
endfunction()

# The parent of <ref> in the bare remote of the case, or "" when there is none: a missing ref is a
# judged failure of the case, noted like any other, and the next case still runs.
function(commit_parent out ref)
  set(parent "")
  scfa_ask(got_parent WHY "the parent of the ref in the bare remote of the case"
    EACH_END_BECAUSE "a missing ref is noted below, and the next case still runs"
    COMMAND "${RAISE_TOOLS_GIT}" "--git-dir=${bare}" rev-parse --verify --quiet "${ref}^" ERROR_VARIABLE err)
  set(rc "${got_parent_END}")
  if(NOT rc EQUAL 0)
    wrong("git rev-parse ${ref}^ in ${bare} ended with ${rc}: ${err}")
  else()
    string(STRIP "${got_parent}" parent)
  endif()
  set(${out} "${parent}" PARENT_SCOPE)
endfunction()

# The text of <path> at <ref> in the bare remote of the case, by git itself, or "" when there is none.
function(bare_show out ref path)
  set(text "")
  scfa_ask(got_text WHY "the text of a file at a ref in the bare remote of the case"
    EACH_END_BECAUSE "a missing file is noted below, and the next case still runs"
    COMMAND "${RAISE_TOOLS_GIT}" "--git-dir=${bare}" show "${ref}:${path}" ERROR_VARIABLE err)
  set(rc "${got_text_END}")
  if(NOT rc EQUAL 0)
    wrong("git show ${ref}:${path} in ${bare} ended with ${rc}: ${err}")
  else()
    set(text "${got_text}")
  endif()
  set(${out} "${text}" PARENT_SCOPE)
endfunction()

# The text of <path>, or "" when it is not there.
function(read_or_empty out path)
  set(text "")
  if(EXISTS "${path}")
    file(READ "${path}" text)
  endif()
  set(${out} "${text}" PARENT_SCOPE)
endfunction()

# The branch <branch> stands in the bare remote and carries <part> in its settings file.
function(expect_raised label branch part)
  branch_tip(tip "${branch}")
  if(tip STREQUAL "")
    wrong("${label}: no branch ${branch} stands in the bare remote")
    return()
  endif()
  bare_show(text "${branch}" cmake/settings/tools.cmake)
  expect_has("${label}" "${text}" "${part}")
endfunction()

