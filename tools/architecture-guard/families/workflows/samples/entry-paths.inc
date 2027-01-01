// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Fixture declarations included in the rule that executes them.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#rule-coverage

    static constexpr std::array retiredNames{"scfa-re.cmd", "scfa-re.cmake"};
    static constexpr auto workflow = ".github/workflows/release.yml";
    static constexpr auto action = ".github/actions/play/action.yml";
    static constexpr auto launcher = "launch/windows/play-dev.cmd";
    static constexpr std::array<WorkflowSource, 1> launchers{{{launcher, "@echo off\n"}}};
    static constexpr std::array<WorkflowSource, 2> scripts{
      {{"cmake/launch/scfa.cmake", ""}, {"tools/linux/toolchain.sh", ""}}
    };
    static constexpr std::array<PlantedBreach<WorkflowSample>, 10> breaches{
      {{{workflow, "jobs: {release: {steps: [{run: 'sh launch/scfa-re release --list'}]}}\n"},
        {workflow, 1, "an earlier name or place"}},
       {{workflow, "jobs: {release: {steps: [{run: './launch/windows/start.cmd'}]}}\n"},
        {workflow, 1, "launch/windows/start.cmd, which is not there"}},
       {{workflow, R"(jobs:
  release:
    steps:
      - run: ./scfa check release
        if: hashFiles('launch/windows/start.cmd') != ''
)"},
        {workflow, 5, "launch/windows/start.cmd, which is not there"}},
       {{workflow, "on: {push: {paths: ['launch/windows/start.cmd']}}\n"},
        {workflow, 1, "launch/windows/start.cmd, which is not there"}},
       {{workflow, "env: {STARTER: './launch/windows/start.cmd'}\n"},
        {workflow, 1, "launch/windows/start.cmd, which is not there"}},
       {{workflow, "jobs: {release: {steps: [{run: './scfa-re release'}]}}\n"},
        {workflow, 1, "an earlier name or place"}},
       {{action, "runs: {steps: [{run: '.\\launch\\windows\\start.cmd'}]}\n"},
        {action, 1, "launch/windows/start.cmd, which is not there"}},
       {{workflow, "jobs: {build: {steps: [{run: 'bash tools/toolchain.sh'}]}}\n", scripts},
        {workflow, 1, "tools/toolchain.sh, which is not there"}},
       {{action, "runs: {steps: [{run: 'bash $GITHUB_ACTION_PATH/removed.sh'}]}\n"},
        {action, 1, "removed.sh, which is not there"}},
       {{workflow, "jobs: {build: {steps: [{run: 'cmake -P ./cmake/removed.cmake'}]}}\n"},
        {workflow, 1, "cmake/removed.cmake, which is not there"}}}
    };
    static constexpr std::array<WorkflowSample, 7> clean{
      {{workflow, "jobs: {release: {steps: [{name: 'formerly launch/scfa-re', run: './scfa check release'}]}}\n"},
       {workflow, "jobs: {release: {steps: [{run: './launch/windows/play-dev.cmd'}]}}\n", launchers},
       {action, "runs: {steps: [{run: 'cmake -P \"$repo/cmake/launch/scfa.cmake\"'}]}\n", scripts},
       {workflow, "jobs: {release: {steps: [{run: 'cd ./scfa-re'}]}}\n"},
       {workflow,
        "jobs: {release: {steps: [{uses: 'actions/checkout@ref', with: {repository: 'Draiget/scfa-re'}}]}}\n"},
       {workflow, "jobs: {build: {steps: [{run: 'bash tools/linux/toolchain.sh'}]}}\n", scripts},
       {workflow, "jobs: {build: {steps: [{name: 'example tools/missing.sh', run: 'true'}]}}\n"}}
    };
