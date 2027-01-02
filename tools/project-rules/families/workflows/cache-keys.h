// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Cache saving, path and key agreement, and retained keys.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "inputs.h"

#include <array>

namespace architecture_check
{
  struct WorkflowCacheKeys
  {
    using Facts = WorkflowTree;

    static constexpr std::string_view id = "workflow-cache-keys";
    static constexpr std::string_view action = ".github/actions/save-cache/action.yml";
    static constexpr std::string_view downloads = ".github/workflows/cache-downloads.yml";
    static constexpr std::string_view workflow = ".github/workflows/example.yml";
    static constexpr auto saves = R"(runs:
  steps:
    - uses: actions/cache/save@ref
      if: >-
        always() && github.ref == format('refs/heads/{0}', github.event.repository.default_branch) &&
        contains(fromJSON('["push"]'), github.event_name)
)";
    static constexpr auto baseline = R"(jobs:
  cache:
    steps:
      - {uses: 'actions/cache/restore@ref', with: {path: deps, key: "deps-${{ hashFiles('tools.cmake') }}"}}
      - {uses: 'actions/cache/restore@ref', with: {path: deps, key: "windows-${{ hashFiles('tools.cmake') }}"}}
      - {uses: 'actions/cache/restore@ref', with: {path: deps, key: third-1}}
      - {uses: 'actions/cache/restore@ref', with: {path: deps, key: fourth-1}}
      - {uses: 'actions/cache/restore@ref', with: {path: deps, key: fifth-1}}
)";
    static constexpr std::array<WorkflowSource, 2> inventory{{{action, saves}, {".github/workflows/a.yml", baseline}}};
    static constexpr auto kept = R"(jobs:
  tidy:
    steps:
      - env:
          KEPT: |
            deps- deps-${{ hashFiles('tools.cmake') }}
            windows- windows-${{ hashFiles('tools.cmake') }}
            third- third-1
            fourth- fourth-1
)";
    static constexpr std::array<WorkflowSource, 3> withLineEnds{
      {{action, saves}, {".github/workflows/a.yml", baseline}, {kCacheAttributes, "tools.cmake text eol=lf\n"}}
    };
    static constexpr std::array breaches{
      PlantedBreach<WorkflowSample>{
        {workflow, "jobs: {j: {steps: [{'uses': 'actions/cache/save@ref'}]}}\n", inventory},
        {workflow, 1, "it saves in the cache itself"}
      },
      PlantedBreach<WorkflowSample>{
        {workflow, "jobs: {j: {steps: [{uses: 'actions/cache@ref'}]}}\n", inventory},
        {workflow, 1, "it saves in the cache itself"}
      },
      PlantedBreach<WorkflowSample>{
        {workflow, "jobs: {j: {steps: [{uses: 'actions/setup-go@ref'}]}}\n", inventory},
        {workflow, 1, "setup-go saves in the cache"}
      },
      PlantedBreach<WorkflowSample>{
        {workflow,
         "jobs: {j: {steps: [{uses: 'actions/cache/restore@ref', with: {path: build/linux-x64/headless}}]}}\n",
         inventory},
        {workflow, 1, "it stores what the build made"}
      },
      PlantedBreach<WorkflowSample>{
        {workflow,
         "jobs: {j: {steps: [{uses: 'actions/cache/restore@ref', with: {path: '${{ github.workspace }}/build'}}]}}\n",
         inventory},
        {workflow, 1, "it stores what the build made"}
      },
      PlantedBreach<WorkflowSample>{
        {workflow,
         "jobs: {j: {steps: [{uses: 'actions/cache/restore@ref', with: {path: other, key: third-1}}]}}\n",
         inventory},
        {workflow, 1, "the paths of third-1"}
      },
      PlantedBreach<WorkflowSample>{
        {workflow,
         R"(jobs: {j: {steps: [{uses: 'actions/cache/restore@ref', with: {path: deps, key: "deps-${{ hashFiles('other.cmake') }}"}}]}}
)",
         inventory},
        {workflow, 1, "the key of deps-"}
      },
      PlantedBreach<WorkflowSample>{
        {downloads, kept, inventory},
        {kCacheAttributes, 1, "has other line ends on Windows"}
      },
      PlantedBreach<WorkflowSample>{
        {downloads,
         R"(jobs:
  tidy:
    steps:
      - env:
          KEPT: |
            deps- deps-${{ hashFiles('wrong.cmake') }}
            third- third-1
            fourth- fourth-1
            fifth- fifth-1
)",
         inventory},
        {downloads, 5, "it keeps deps-"}
      },
      PlantedBreach<WorkflowSample>{
        {action,
         "runs: {steps: [{uses: 'actions/cache/save@ref', if: 'contains(github.event_name, github.ref)'}]}\n",
         std::span<const WorkflowSource>(inventory).subspan(1)},
        {action, 1, "another branch than the default one"}
      },
      PlantedBreach<WorkflowSample>{
        {downloads, "jobs: {tidy: {steps: [{run: echo ready}]}}\n", inventory},
        {downloads, 1, "no longer sees which entries it keeps"}
      }
    };
    static constexpr std::array<WorkflowSample, 2> clean{
      {{downloads, kept, withLineEnds},
       {workflow,
        "jobs: {j: {steps: [{uses: 'actions/setup-go@ref', with: {'cache': false}}]}}\n"
        "# uses: actions/cache/save@ref\n",
        inventory}}
    };

    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
