# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Checks the game's generated notes against a fixture repository.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

# The notes of a release, from the commits of a small repository to the files that go out: which commits and which
# release before it tools/release/inspect-release.cmake takes, and that no letter is lost on the way. With the real Git and the
# real program; ReleaseNotesTests.cpp has what the texts say. ctest runs it as `release_notes`:
#
#   cmake -DWORK=<a folder of its own> -P tests/launch/release-notes.cmake
#
# It uses no network and writes some kB into WORK, and the program into build/release-tool.
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")
cmake_path(SET ROOT NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..")
set(SCFA_ROOT "${ROOT}")
cmake_path(GET WORK PARENT_PATH build)
scfa_delete("${WORK}" IN "${build}" WHY "start the bounded release fixture without earlier outputs")
scfa_mark(mark_failed "${WORK}")
if(mark_failed)
  scfa_fault(file-stays FOUND "${WORK} could not be marked: ${mark_failed}"
    NEEDED "a fixture folder owned by this checkout" NEXT "Check write access to the test build folder")
endif()
file(MAKE_DIRECTORY "${WORK}/zips")

function(git)
  scfa_run(WHY "prepare the isolated release history fixture"
    COMMAND git -c user.name=t -c user.email=t@t -c commit.gpgsign=false -c core.autocrlf=false ${ARGN}
    WORKING_DIRECTORY "${WORK}" OUTPUT_VARIABLE said ERROR_VARIABLE error)
endfunction()

# A commit of <file> with the text <message>, one minute after the last one, so that the order of the tags is certain.
set(minute 10)
function(commit file message)
  math(EXPR minute "${minute} + 1")
  set(minute ${minute} PARENT_SCOPE)
  set(ENV{GIT_AUTHOR_DATE} "2026-11-20T12:${minute}:00Z")
  set(ENV{GIT_COMMITTER_DATE} "2026-11-20T12:${minute}:00Z")
  scfa_write("${WORK}/${file}" CONTENT "${minute}" WHY "write a bounded release fixture")
  scfa_write("${WORK}/message" CONTENT "${message}" WHY "write a bounded release fixture")
  git(add "${file}")
  git(commit -q -F message)
endfunction()

# The versions are from before the project, as docs/changelog/data has no file of theirs.
git(init -q)
# What somebody set for the terminal of an old Windows must not reach the notes.
git(config i18n.logOutputEncoding ISO-8859-1)
commit(one "feat(ui): one\n\nPlayer-Note: The first note.")
commit(tools/release/faf/2019.11.013.md "docs: the notes for FAF")
git(tag 2019.11.013)
commit(two "feat(ui): two\n\nPlayer-Note: Été — “two” ✓; and a half.")
git(tag 2019.11.014)
commit(data/fa-lua/three "fix(ui): three\n\nPlayer-Note: Only in our copy of FAF's Lua.")
git(tag 2019.11.015-nightly)
commit(four "fix(sim): four (#4)\n\nPlayer-Note: [changed] The fourth.")
git(tag -a -m x not.a.release)

# The program asks this repository in place of the checkout, and GitHub at an address that nobody answers.
set(ENV{GIT_DIR} "${WORK}/.git")
set(ENV{GH_HOST} "127.0.0.1:9")
set(ENV{GH_TOKEN} none)

# The release inspector has to end with <wanted> and to say <text>.
function(expect what wanted text)
  scfa_ask(said WHY "inspect the ${what} release fixture" ENDS 0 1 3
    COMMAND "${CMAKE_COMMAND}" "-DSCFA_STARTS_ELSEWHERE=release fixture owns its input package paths"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../tools/release/inspect-release.cmake" ${ARGN}
    WORKING_DIRECTORY "${WORK}" ERROR_VARIABLE error)
  string(APPEND said "\n${error}")
  if(NOT said_END EQUAL wanted OR NOT "${said}" MATCHES "${text}")
    scfa_fault(program-end FOUND "${what}: status ${said_END}; ${said}"
      NEEDED "status ${wanted} and the diagnostic '${text}'" NEXT "Check the release inspector against this fixture")
  endif()
endfunction()

# The file has to have each text after its name.
function(expect_in file)
  file(READ "${WORK}/${file}" text)
  foreach(part IN LISTS ARGN)
    string(FIND "${text}" "${part}" at)
    if(at EQUAL -1)
      scfa_fault(test-inputs FOUND "${file} is missing the expected text: ${part}"
        NEEDED "the generated release notes contain this entry" NEXT "Check the release notes fixture output")
    endif()
  endforeach()
endfunction()

scfa_write("${WORK}/zips/SHA256SUMS.txt" CONTENT "0  scfa-engine-2019.11.016-x64.zip\n" WHY "write a bounded release fixture")
scfa_ask(head WHY "identify the last fixture commit" ENDS 0 COMMAND git rev-parse HEAD WORKING_DIRECTORY "${WORK}")
set(ENV{SHA} "${head}")
set(ENV{PREVIOUS} 2019.11.015-nightly)
set(ENV{NOTE} "One; two \"three\" $x \\y.")
unset(ENV{PARITY_RUN})

# A nightly: what came since the nightly before it.
set(ENV{TAG} 2019.11.016-nightly)
unset(ENV{RELEASE})
expect("a nightly" 0 "1 player notes since 2019\\.11\\.015-nightly.*1 commits since 2019\\.11\\.015-nightly"
  notes zips notes.md player-notes.md)
expect_in(player-notes.md "## scfa-re 2019.11.016-nightly\n\n- The fourth.\n")
expect_in(notes.md "A nightly build of master"
  "## What changed since 2019.11.015-nightly\n\n### Gameplay\n\n- ![Changed]"
  "\n[All commits since 2019.11.015-nightly (1)](https://github.com/Draiget/scfa-re/compare/2019.11.015-nightly...2019.11.016-nightly)\n\n## Checks\n"
  "One\; two \"three\" $x \\y.\n")

# A release: its list goes back to the release before it, and that of the commits to the nightly.
set(ENV{TAG} 2019.11.016)
set(ENV{RELEASE} true)
expect("a release" 0 "1 commits since" notes zips notes.md player-notes.md)
expect_in(notes.md "Release 2019.11.016, built" "## What changed since 2019.11.014\n\n### Gameplay\n" "Only in our copy"
  " · [All commits since 2019.11.015-nightly (1)](")
set(ENV{PREVIOUS} 2019.11.014)
expect("a release after a release" 0 "2 commits since 2019\\.11\\.014" notes zips notes.md player-notes.md)
expect_in(player-notes.md "- Only in our copy of FAF's Lua.\n- The fourth.\n") # the oldest first

# The draft for FAF goes back to the last release that went there, with each letter as it was written.
expect("a draft" 0 "draft\\.md: 2 notes for FAF since 2019\\.11\\.013" faf-draft sha=HEAD tag=2019.11.016 out=draft.md)
expect_in(draft.md "Notes for FAF, 2019.11.016."
  "\n## Bug Fixes\n\n- The fourth.\n\n## Features\n\n- Été — “two” ✓\; and a half.\n"
  "\n# All changes since 2019.11.013\n\n## Gameplay\n\n- The fourth.\n\n## Interface\n\n- Été")
expect("a draft that is there" 1 "exists" faf-draft sha=HEAD tag=2019.11.016 out=draft.md)
expect("a draft written again" 0 "1 notes for FAF since 2019\\.11\\.014"
  faf-draft sha=HEAD tag=2019.11.016 previous=2019.11.014 out=draft.md force)
string(TIMESTAMP month "%Y.%m" UTC)
expect("the first of a month" 0 "Notes for FAF, ${month}\\.001\\." faf-draft sha=HEAD print)
git(tag "${month}.008-nightly")
git(tag "${month}.04")
expect("the next of a month" 0 "Notes for FAF, ${month}\\.009\\." faf-draft sha=HEAD print)
expect("no such word" 1 "has no word 'tags=1'" faf-draft tags=1)
expect("no such commit" 1 "" faf-draft sha=nobody print)

# GitHub's gh says which release carried notes for FAF without a file in its commit.
if(NOT CMAKE_HOST_WIN32) # CMake starts no script by its name there
  scfa_write("${WORK}/bin/gh" CONTENT "#!/bin/sh\n[ \"$3\" = 2019.11.014 ] && printf 'main.exe\\nfaf-notes.json\\n'\n" WHY "write a bounded release fixture")
  file(CHMOD "${WORK}/bin/gh" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
  set(ENV{PATH} "${WORK}/bin:$ENV{PATH}")
  expect("a release that GitHub knows" 0 "1 notes for FAF since 2019\\.11\\.014"
    faf-draft sha=HEAD tag=2019.11.016 out=asked.md)
endif()

# A release made beside master, with its changelog alone on top of a commit of master, is behind the commits after that
# one. The commit it was made from is not after it, and neither is the release itself.
git(branch master-goes-on)
commit(tools/release/faf/2019.11.017.md "docs(changelog): 2019.11.017")
git(tag 2019.11.017)
git(switch -q master-goes-on)
expect("the commit under a release" 0 "2 notes for FAF since 2019\\.11\\.013|1 notes for FAF since 2019\\.11\\.014"
  faf-draft sha=HEAD tag=2019.11.018 out=under.md)
commit(five "feat(ui): five\n\nPlayer-Note: The fifth.")
file(MAKE_DIRECTORY "${WORK}/tools/release/faf")
commit(tools/release/faf/2019.11.017.md "docs(changelog): 2019.11.017 on master")
expect("after a release beside master" 0 "1 notes for FAF since 2019\\.11\\.017"
  faf-draft sha=HEAD tag=2019.11.018 out=after.md)
expect("the release beside master itself" 0 "notes for FAF since 2019\\.11\\.017"
  faf-draft sha=2019.11.017 tag=2019.11.018 out=itself.md)

expect("the files for FAF" 0 "faf-notes\\.json: 1 summary and 1 listed notes for FAF"
  faf-notes tag=2019.11.016 in=draft.md out=zips/faf-notes.json markdown=zips/faf-notes.md)
expect_in(zips/faf-notes.json "\"release_url\": \"https://github.com/Draiget/scfa-re/releases/tag/2019.11.016\"")
expect_in(zips/faf-notes.md "## Engine 2019.11.016\n\n### Bug Fixes\n\n- The fourth.\n")
scfa_write("${WORK}/draft.md" CONTENT "# Summary\n\n## Speed\n\n- Faster.\n" WHY "write a bounded release fixture")
expect("a category that FAF lacks" 1 "draft\\.md: line 3: 'Speed' is not one of FAF's categories"
  faf-notes tag=2019.11.016 in=draft.md out=zips/faf-notes.json)
scfa_delete("${WORK}" IN "${build}" WHY "the release fixture has finished")
