include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The scripts that a job of GitHub starts beside a build, tried with small files. Each writes some kB, into its own folder.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/marks/test.cmake")

function(scfa_add_script_tests_of_github_jobs)
  scfa_test_script(kept_edits LABEL Launch
    BREAKS "a new patch or release of a library deletes what somebody changed in its folder"
    CMAKE "-DWORK=${PROJECT_BINARY_DIR}/kept-edits-test" -P "${PROJECT_SOURCE_DIR}/tests/launch/kept-edits.cmake"
    READS cmake/deps/dependencies.cmake cmake/deps/edits-in-downloads.cmake)
  scfa_test_script(red_job LABEL Launch
    BREAKS "a failed job on GitHub keeps nothing that shows why it failed"
    CMAKE "-DWORK=${PROJECT_BINARY_DIR}/red-job-test" -P "${PROJECT_SOURCE_DIR}/tests/launch/red-job.cmake"
    READS cmake/launch/github/failed-job-evidence.cmake cmake/launch/github/client-size-change.cmake
      cmake/launch/github/append-to-step-summary.cmake)
  scfa_test_script(cache_entries LABEL Launch
    BREAKS "GitHub's cache fills up with entries that nobody reads, or loses one that is read"
    CMAKE "-DWORK=${PROJECT_BINARY_DIR}/cache-entries-test" -P "${PROJECT_SOURCE_DIR}/tests/launch/prove-replaced-entries-are-deleted.cmake"
    READS cmake/launch/github/replaced-cache-entries.cmake cmake/launch/github/append-to-step-summary.cmake
      cmake/settings/github-cache-entries.cmake)
  scfa_test_script(launch_raise_tools LABEL Launch
    BREAKS "the nightly raise of versions is refused by GitHub and nobody is told, or it overwrites what somebody pushed"
    CMAKE "-DWORK=${PROJECT_BINARY_DIR}/raise-tools-test" -P "${PROJECT_SOURCE_DIR}/tests/launch/raise-tools-test.cmake"
    READS .github/scripts/raise-tools.sh .github/scripts/tool-updates-report.sh cmake/base/tools)
  # Built by itself, as `scfa test <how> replays` and the jobs at GitHub build it.
  scfa_test_script(replays_tool LABEL Launch
    BREAKS "nobody can play a recorded game: the program that does it no longer builds where the game is not built"
    CMAKE -P "${PROJECT_SOURCE_DIR}/cmake/launch/build-replays-program.cmake"
    READS tools/replays src/online src/platform cmake/deps cmake/base cmake/launch/build-replays-program.cmake)
  set_tests_properties(replays_tool PROPERTIES COST 90)
endfunction()
