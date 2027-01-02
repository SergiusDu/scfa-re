// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Rules that GitHub Actions YAML can settle without starting a program.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "../../core/evaluation.h"
#include "branch-input.h"
#include "build-filter.h"
#include "cache-keys.h"
#include "github-cache-inventory.h"
#include "check-guard.h"
#include "check-start.h"
#include "compiled-cache.h"
#include "composite-folders.h"
#include "command-triggers.h"
#include "commit-containers.h"
#include "direct-build.h"
#include "download-retries.h"
#include "entry-commands.h"
#include "entry-paths.h"
#include "fork-guide.h"
#include "privileged-start.h"
#include "start-before-checkout.h"
#include "suppressions.h"
#include "test-names.h"
#include "tool-order.h"
#include "tool-values.h"
#include "unfinished-comments.h"

namespace architecture_check
{
  inline constexpr std::string_view kScriptLintWorkflow = ".github/workflows/script-lint.yml";

  struct LogsGuard
  {
    using Facts = WorkflowFile;

    static constexpr std::string_view id = "workflow-log-guard";
    static constexpr auto path = ".github/workflows/asan.yml";
    static constexpr auto plain = R"(jobs:
  windows:
    steps:
      - run: Get-ChildItem tmp/logs/*.log
        if: cancelled()
)";
    static constexpr std::array<PlantedBreach<WorkflowSample>, 4> breaches{
      {{{path, plain}, {path, 4, "a step reads tmp/logs"}},
       {{path, "jobs: {windows: {steps: [{'run': 'Get-ChildItem tmp/logs/*.log'}]}}\n"},
        {path, 1, "a step reads tmp/logs"}},
       {{path, R"(jobs:
  windows:
    steps:
      - uses: owner/upload@ref
        with:
          path: tmp/logs/*.log
)"},
        {path, 6, "a step reads tmp/logs"}},
       {{path, R"(jobs:
  windows:
    steps:
      - run: Get-ChildItem tmp/logs/*.log
        if: cancelled() || hashFiles('tmp/logs/*.log') != ''
)"},
        {path, 4, "a step reads tmp/logs"}}}
    };
    static constexpr std::array<WorkflowSample, 2> clean{
      {{path, R"(jobs:
  windows:
    steps:
      - 'run': >-
          Get-ChildItem
          tmp/logs/*.log
        'if': >-
          cancelled() &&
          hashFiles('tmp/logs/*.log') != ''
)"},
       {path, "jobs: {windows: {steps: [{name: 'Read tmp/logs/*.log', run: echo ready}]}}\n"}}
    };

    static void Judge(const Facts& file, Faults& faults);
  };

  struct ScriptLintWorkflow
  {
    using Facts = WorkflowTree;

    static constexpr std::string_view id = "workflow-script-lint";
    static constexpr auto commands = R"(jobs:
  lint:
    steps:
      - run: kinds=$(sh ./scfa check --kinds)
      - run: sh ./scfa check script-lint
)";
    static constexpr std::array<PlantedBreach<WorkflowSample>, 7> breaches{
      {{{kScriptLintWorkflow, R"(on:
  pull_request:
    paths: ['**.sh']
jobs:
  lint:
    steps:
      - run: kinds=$(sh ./scfa check --kinds)
      - run: sh ./scfa check script-lint
)"},
        {kScriptLintWorkflow, 3, "second list"}},
       {{kScriptLintWorkflow, R"(jobs:
  lint:
    steps:
      - run: kinds=$(sh ./scfa check)
      - run: sh ./scfa check script-lint
)"},
        {kScriptLintWorkflow, 1, "--kinds"}},
       {{kScriptLintWorkflow, R"(jobs:
  lint:
    steps:
      - run: kinds=$(sh ./scfa check --kinds)
      - run: true
)"},
        {kScriptLintWorkflow, 1, "script-lint"}},
       {{kScriptLintWorkflow, R"('on': {pull_request: {'paths-ignore': ['**.sh']}}
jobs:
  lint:
    steps:
      - run: kinds=$(sh ./scfa check --kinds)
      - run: sh ./scfa check script-lint
)"},
        {kScriptLintWorkflow, 1, "second list"}},
       {{kScriptLintWorkflow, R"(filter: &filter {paths: ['**.sh']}
on:
  pull_request: *filter
jobs:
  lint:
    steps:
      - run: kinds=$(sh ./scfa check --kinds)
      - run: sh ./scfa check script-lint
)"},
        {kScriptLintWorkflow, 1, "second list"}},
       {{}, {kScriptLintWorkflow, 1, "is missing"}},
       {{kScriptLintWorkflow, R"(jobs:
  lint:
    steps:
      - run: echo 'sh ./scfa check --kinds'
      - run: sh ./scfa check script-lint
)"},
        {kScriptLintWorkflow, 1, "--kinds"}}}
    };
    static constexpr std::array<WorkflowSample, 2> clean{
      {{kScriptLintWorkflow, commands}, {kScriptLintWorkflow, R"(on: [push, pull_request]
jobs:
  lint:
    steps:
      - 'run': >-
          sh ./scfa
          check --kinds
      - run: sh ./scfa check script-lint
)"}}
    };

    static void Judge(const Facts& tree, Faults& faults);
  };

  using WorkflowRules = RuleList<
    FileRule<LogsGuard>,
    TreeRule<ScriptLintWorkflow>,
    TreeRule<CacheStores>,
    TreeRule<WorkflowCacheModes>,
    TreeRule<CompiledCacheOrder>,
    TreeRule<WorkflowCacheKeys>,
    TreeRule<WorkflowBuildFilter>,
    TreeRule<DirectWorkflowBuild>,
    TreeRule<WorkflowEntryPaths>,
    TreeRule<WorkflowCommandNames>,
    TreeRule<WorkflowCommandTriggers>,
    FileRule<WorkflowDownloadRetries>,
    TreeRule<WorkflowCompositeFolders>,
    FileRule<WorkflowUnfinishedComments>,
    FileRule<WorkflowSuppressions>,
    TreeRule<WorkflowToolValues>,
    TreeRule<WorkflowCommitContainers>,
    FileRule<WorkflowToolOrder>,
    FileRule<WorkflowStartBeforeCheckout>,
    TreeRule<WorkflowCheckStart>,
    FileRule<WorkflowPrivilegedStart>,
    TreeRule<WorkflowForkGuide>,
    FileRule<WorkflowBranchInput>,
    TreeRule<WorkflowCheckGuard>,
    TreeRule<WorkflowTestNames>>;
} // namespace architecture_check
