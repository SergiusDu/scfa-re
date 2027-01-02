# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# What a workflow writes itself, and why it cannot come from cmake/settings/tools.cmake: a workflow step runs before
# a checkout, or types what a person would, so the text stands in the workflow and this file allows exactly it.
# Tests alone read the scfa_workflow_writes rows (tests/launch/ToolRules.cpp, and the rule workflow-tool-values in
# tools/project-rules, which reads them with the rows of tools.cmake).
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#
#   scfa_workflow_writes(<workflow, or ANY> "<the text in its line>" "<why it cannot come from tools.cmake>")

scfa_workflow_writes(ANY "install -y --no-install-recommends git ca-certificates zstd"
  "a container has neither git for the checkout nor zstd for the caches, and before the checkout there is no file")
scfa_workflow_writes(ANY "apt-get install -y --no-install-recommends gdb"
  "it reads the stack of a test that crashed, on whichever system the job has, and nothing is built with it")
scfa_workflow_writes(command "brew install fish"
  "it types the command in this shell, whichever version people have, and nothing is built with it")
scfa_workflow_writes(command "apt-get install -y fish zsh"
  "it types the command in these shells, whichever version people have, and nothing is built with them")
scfa_workflow_writes(build-settings "apt-get install -y --no-install-recommends cmake"
  "it needs one that is older than the row, to see that scfa replaces it")
scfa_workflow_writes(asan "container: ubuntu:"
  "it seldom builds another commit than its own, and a job in front that reads the image would delay each run")
scfa_workflow_writes(replay-check "-DSCFA_CALL_HASH_BUILD=ON"
  "it also builds commits from before a preset that has it")
scfa_workflow_writes(android-client "-DSCFA_LINKER_CACHE=ON"
  "the shipped Android client keeps RELEASE mode (which has no LINKER_CACHE) while caching ThinLTO objects to cut link time from ~6m to ~30s")
