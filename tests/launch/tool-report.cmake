include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Checks what the job of each night keeps of the report of the night before when a server is silent, and what it writes to
# the issue. ctest runs it as `tool_report`, with -DWORK=<folder of the build> for that report.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
include("${CMAKE_CURRENT_LIST_DIR}/tool-answers.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")

# ---- What is kept ----

scfa_read_tools("${rows}" names tool)
set(COMMIT_SILENT ON)
set(BEFORE "${WORK}/before.md")
set(old_row [=[| `LIBRARY first` | 1.0 | [CVE-kept](https://osv.dev/vulnerability/CVE-kept) | ; [ ] [ ${X} @@ \ and \| | 1.3 | drawing alone |]=])
string(CONCAT text "${old_row}\n" [=[
## Known vulnerabilities

A raise is the way out; where the newest release has it too, somebody judges it. Nothing waits for that.

| Row | Now | Id | What it is | First release without it | What a raise has to show |
|---|---|---|---|---|---|
| `LIBRARY first` | 0.9 | [CVE-changed](https://osv.dev/vulnerability/CVE-changed) | old release | 1.3 | drawing alone |
| `LIBRARY first` | 1.0 | [CVE-1](https://osv.dev/vulnerability/CVE-1) | old wording | 1.3 | drawing alone |
| `LIBRARY second` | 2.0 | [CVE-2](https://osv.dev/vulnerability/CVE-2) | judged by now | 2.1 | recorded games |
| `LIBRARY second` | 2.0 | [CVE-second](https://osv.dev/vulnerability/CVE-second) | old second row | 2.1 | recorded games |
| `LIBRARY removed` | 1.0 | [CVE-removed](https://osv.dev/vulnerability/CVE-removed) | removed row | 1.3 | drawing alone |
| `LIBRARY first` | 1.0 | [CVE-wrong](https://osv.dev/vulnerability/CVE-link) | mismatched link | 1.3 | drawing alone |
| `LIBRARY first` | 1.0 | [CVE-short](https://osv.dev/vulnerability/CVE-short) | too few cells |
]=] "${old_row}\n" [=[

## Another table

| `LIBRARY first` | 1.0 | [CVE-outside](https://osv.dev/vulnerability/CVE-outside) | outside the table | 1.3 | drawing alone |

## Can be raised

| Row | Now | Newest | Raised |
|---|---|---|---|
| `LIBRARY first` | 1.0 | 1.3 | old free release |
| `LIBRARY second` | 1.9 | 2.1 | outdated pin |

## Held back

| Row | Now | Newest | Why, and what it takes |
|---|---|---|---|
| `LIBRARY third` | 3.0 | 3.1 | old hold |
]=] "| `IMAGE example` | sample:1.0@sha256:${digest} | sample:1.0@sha256:${new_digest} | old digest |\n")
scfa_write("${BEFORE}" CONTENT "${text}" WHY "the report of the night before")

answers(CVE-2,CVE-3)
look()
has("a silent source keeps its old row" "${todo}" "CVE-kept")
has("the issue row stays byte for byte" "${todo}" "\n${old_row}\n")
lacks("a changed release drops the row" "${todo}" "CVE-changed")
lacks("an answering source drops a missing id" "${todo}" "CVE-second")
string(REGEX MATCHALL "vulnerability/CVE-kept" kept "${todo}")
if(NOT kept STREQUAL "vulnerability/CVE-kept")
  message(SEND_ERROR "Only the row inside the table belongs in the report: ${kept}")
endif()
foreach(id IN ITEMS removed wrong short outside)
  lacks("only complete rows of current tools in the right table" "${todo}" "CVE-${id}")
endforeach()

set(COMMIT_SILENT OFF)
set(ANSWER "")
look()
has("OSV is silent for every row" "${todo}" "CVE-second")
lacks("a judged id drops out during total silence" "${todo}" "CVE-2]")

set(ANSWER [[{"results":[{"vulns":[{"id":"o"}]},{"vulns":[{"id":"o"}]},{"next_page_token":"x","vulns":[{"id":"CVE-1"}]},{},{},{"vulns":[{"id":"CVE-2"},{"id":"CVE-3"}]}]}]])
look()
has("the same id found anew has the fresh answer" "${todo}" "CVE-1) | Bad")
lacks("the same id found anew drops the old wording" "${todo}" "old wording")
has("another id of the paginated source is kept" "${todo}" "CVE-kept")

foreach(nothing IN ITEMS "null" "{\"vulns\":[{}]}")
  set(ANSWER "{\"results\":[{\"vulns\":[{\"id\":\"o\"}]},{\"vulns\":[{\"id\":\"o\"}]},${nothing},{},{},{}]}")
  look()
  has("${nothing} is no answer, so the row stays" "${todo}" "CVE-kept")
  if(NOT silent MATCHES "first")
    message(SEND_ERROR "${nothing} for a tool counts as an answer: ${silent}")
  endif()
endforeach()

function(scfa_newest_release out source)
  if(source STREQUAL "docker:example")
    set(${out} "1.1" PARENT_SCOPE)
  else()
    set(${out} "" PARENT_SCOPE)
  endif()
endfunction()
function(scfa_image_digest out image)
  set(${out} "" PARENT_SCOPE)
endfunction()
set(tool_LIBRARY_third_NEWEST github:One/third)
scfa_read_tools("scfa_image(example RELEASE sample:1.0@sha256:${digest}\n  NEWEST docker:example)" image_names tool)
scfa_find_releases(releases raises silent ${names} ${image_names})
has("the free release stays in its table" "${releases}"
  "| Row | Now | Newest | Raised |\n|---|---|---|---|\n| `IMAGE example` | sample:1.0 | 1.1 |  |\n| `LIBRARY first` | 1.0 | 1.3 | old free release |")
has("the held release stays in its table" "${releases}" "| Row | Now | Newest | Why, and what it takes |\n|---|---|---|---|\n| `LIBRARY third` | 3.0 | 3.1 | old hold |")
lacks("a changed release drops the old suggestion" "${releases}" "outdated pin")
has("a fresh release takes precedence over a silent digest" "${releases}" "| `IMAGE example` | sample:1.0 | 1.1 |")
lacks("the release key spans both tables" "${releases}" "old digest")
if(raises)
  message(SEND_ERROR "Retained release rows made a raise request: ${raises}")
endif()
scfa_write("${BEFORE}" CONTENT "" WHY "an issue without a text")
answers(CVE-1 - - CVE-2,CVE-3)
look()
has("an empty prior issue still allows a fresh report" "${todo}" "CVE-1) | Bad")
lacks("an empty prior issue adds no old rows" "${todo}" "CVE-kept")
unset(BEFORE)

# ---- What the job writes ----

if(CMAKE_HOST_UNIX) # The tell job runs its decision in Bash.
  function(shell_block out start)
    string(FIND "${workflow}" "${start}" at)
    set(block "")
    if(NOT at EQUAL -1)
      string(SUBSTRING "${workflow}" ${at} -1 section)
      string(REGEX MATCH "\n        run: \\|-(\n          [^\n]*)+" block "${section}")
      string(REGEX REPLACE "^\n        run: \\|-" "" block "${block}")
      string(REPLACE "\n          " "\n" block "${block}")
    endif()
    set(${out} "${block}" PARENT_SCOPE)
  endfunction()
  file(READ "${CMAKE_CURRENT_LIST_DIR}/../../.github/workflows/tool-updates.yml" workflow)
  # The tell job itself only runs the script beside raise-tools.sh: its text is the block judged below.
  has("the tell job" "${workflow}" "run: bash .github/scripts/tool-updates-report.sh")
  file(READ "${CMAKE_CURRENT_LIST_DIR}/../../.github/scripts/tool-updates-report.sh" issue_block)
  shell_block(before_block "\n      - id: before\n")
  shell_block(output_block "\n      - id: tell\n")
  set(tell_test [=[
RUNNER_TEMP=$(mktemp -d)
trap 'rm -rf -- "$RUNNER_TEMP"' EXIT
GITHUB_OUTPUT="$RUNNER_TEMP/output"
cd "$RUNNER_TEMP"
files=tmp/tool-updates # where the workflow and its part of `check` keep the reports
mkdir -p "$files"
GITHUB_SERVER_URL=https://example.org
GH_REPO=test/checkout
GITHUB_RUN_ID=9
TOOL_ISSUE_TITLE=Tools
gh() {
  case "$1 $2" in
    'api '*) return 1 ;;
    'pr list') ;;
    'issue list')
      [[ " $* " == *' --author github-actions[bot] '* && $* == *'"Tools"'* ]] || return 2
      if [[ $* == *body* ]]; then
        case "$BEFORE_REPLY" in known) echo 'Past report' ;; missing) ;; failed) echo 'Incomplete answer'; return 1 ;; esac
      else
        echo 42
      fi ;;
    'issue edit') printf 'edit %s: %s\n' "$3" "$(cat "$5")" ;;
    'issue close') printf 'close %s\n' "$3" ;;
    *) echo "Unexpected gh command: $*" >&2; return 1 ;;
  esac
}
openssl() { echo marker; }
export RUNNER_TEMP GITHUB_OUTPUT GITHUB_SERVER_URL GH_REPO GITHUB_RUN_ID TOOL_ISSUE_TITLE
export -f gh openssl

check() {
  local said
  said=$(LOOKED=$1 REPORT=$2 WHOLE=${4-yes} GH_TOKEN=fake RAISE_RESULT=success bash -eo pipefail -c "$decision")
  if [[ $said != $3 ]]; then
    printf '%s scan with report <%s> said <%s>\n' "$1" "$2" "$said" >&2
    failed=1
  fi
}

decision=$1
failed=0
check failure '' '::warning::'*
check failure 'A new advisory' 'edit 42: A new advisory'*'Not every source has answered'*
check success 'A new advisory' 'edit 42: A new advisory'
check success '' 'close 42'
check success $'\n' 'close 42'
check failure 'A part' '::warning::'* ''
check success '' '::warning::'* ''

for reply in known missing failed; do
  if [[ -z $2 ]] || ! BEFORE_REPLY=$reply bash -eo pipefail -c "$2" ||
    [[ $reply != failed && ! -f "$files/before.md" ]] ||
    [[ $reply == known && $(cat "$files/before.md") != 'Past report' ]] ||
    [[ $reply == missing && -s "$files/before.md" ]] ||
    [[ $reply == failed && -e "$files/before.md" ]]; then
    echo "Reading the prior issue with reply $reply did not yield the expected file" >&2
    failed=1
  fi
done

for missing in none raises.txt advisories.md releases.md notes.md before.md; do
  : > "$files/before.md"
  raises='fresh raise' advisory=$'fresh advisory\n' release=$'fresh release\n' notes=$'background\n'
  printf '%s' "$raises" > "$files/raises.txt"
  printf '%s' "$advisory" > "$files/advisories.md"
  printf '%s' "$release" > "$files/releases.md"
  printf '%s' "$notes" > "$files/notes.md"
  case "$missing" in
    raises.txt) raises='' ;;
    advisories.md) advisory='' ;;
    releases.md) release='' ;;
    notes.md) notes='' ;;
  esac
  rm -f "$files/$missing" "$GITHUB_OUTPUT"
  outcome=success
  bash -eo pipefail -c "$3" > /dev/null 2>&1 || outcome=failure
  if [[ $missing == none || $missing == before.md ]]; then right=success; else right=failure; fi
  if [[ $outcome != "$right" ]]; then
    printf 'Handoff with missing file <%s> gave wrong outcome <%s>\n' "$missing" "$outcome" >&2
    failed=1
  fi
  expected=$(printf 'raises<<marker\n%s\nmarker\nreport<<marker\n%s%s%s\nmarker' "$raises" "$advisory" "$release" "$notes")
  [[ $missing != none ]] || expected+=$'\nwhole=yes'
  if [[ ! -f "$GITHUB_OUTPUT" || $(cat "$GITHUB_OUTPUT") != "$expected" ]]; then
    printf 'Handoff with missing file <%s> lost output or a delimiter\n' "$missing" >&2
    failed=1
  fi
done
exit "$failed"
]=])
  execute_process(COMMAND bash -eo pipefail -c "${tell_test}" tell-test "${issue_block}" "${before_block}" "${output_block}"
    RESULT_VARIABLE status)
  if(NOT status STREQUAL "0")
    message(SEND_ERROR "The tell job test ended with ${status}")
  endif()
endif()
