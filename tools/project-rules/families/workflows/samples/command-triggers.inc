// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Fixture declarations included in the rule that executes them.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#rule-coverage

    static constexpr auto windows = ".github/workflows/windows-commands.yml";
    static constexpr std::array<WorkflowSource, 3> withLaunchers{
      {{"launch/windows/play.cmd", ""}, {"launch/linux/play.sh", ""}, {typed, R"(on: [pull_request]
jobs:
  typed:
    strategy: {matrix: {system: [ubuntu-26.04, xcode-27, windows-2025]}}
    runs-on: '${{ matrix.system }}'
    steps: [{run: './scfa check command --job typed'}]
)"}}
    };
    static constexpr std::array<PlantedBreach<WorkflowSample>, 6> breaches{
      {{{windows, "on: {push: {paths: ['launch/**', scfa]}}\n", withLaunchers}, {windows, 1, "not for scfa.cmd"}},
       {{typed, R"(on: [pull_request]
jobs:
  typed:
    strategy: {matrix: {system: [ubuntu-24.04, windows-2022]}}
    runs-on: '${{ matrix.system }}'
    steps: [{run: './scfa check command --job typed'}]
)"},
        {typed, 1, "lost xcode-"}},
       {{typed, R"(on: {pull_request: {paths-ignore: ['src/**']}}
jobs:
  typed:
    strategy: {matrix: {system: [ubuntu-26.04, xcode-27, windows-2025]}}
    runs-on: '${{ matrix.system }}'
    steps: [{run: './scfa check command --job typed'}]
)"},
        {typed, 1, "some pull requests only: `paths-ignore`"}},
       {{typed, R"(on: {pull_request: {types: [opened]}}
jobs:
  typed:
    strategy: {matrix: {system: [ubuntu-26.04, xcode-27, windows-2025]}}
    runs-on: '${{ matrix.system }}'
    steps: [{run: './scfa check command --job typed'}]
)"},
        {typed, 1, "some pull requests only: `types`"}},
       {{}, {typed, 1, "lost its start"}},
       {{windows, "on: {push: {paths: ['launch/**', 'scfa*', '!scfa.cmd']}}\n", withLaunchers},
        {windows, 1, "not for scfa.cmd"}}}
    };
    static constexpr std::array<WorkflowSample, 2> clean{
      {{windows, "on: {push: {paths: ['launch/**', 'scfa*']}}\n", withLaunchers},
       {windows, "on: {push: {paths: ['launch/windows/**', scfa.cmd]}}\n", withLaunchers}}
    };
