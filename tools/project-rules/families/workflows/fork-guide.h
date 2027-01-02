// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// The guide for contributors lists each workflow that a fork cannot start, and no other.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#conditions-of-workflows
#pragma once

#include "../../core/evaluation.h"
#include "inputs.h"

namespace architecture_check
{
  struct WorkflowForkGuide
  {
    using Facts = WorkflowTree;
    static constexpr std::string_view id = "workflow-fork-guide";
    static constexpr auto path = ".github/workflows/format-check.yml";
    static constexpr std::array<WorkflowSource, 1> withFormat{{{kForkGuide, R"(# Contributing

### Workflows you cannot run by hand in a fork

- **Format**: checks changed lines using the pull request's base branch.

### Next

- **Network model**: another list.
)"}}};
    static constexpr std::array<WorkflowSource, 1> withoutRow{{{kForkGuide, R"(# Contributing

### Workflows you cannot run by hand in a fork

None.

<!-- - **Format**: a row that nobody sees.
- **Format**: another one. -->

```
- **Format**: an example.
```
)"}}};
    static constexpr std::array<WorkflowSource, 1> withoutReason{
      {{kForkGuide, R"(### Workflows you cannot run by hand in a fork
- **Format**: checks changed lines.
- **Network model**
)"}}
    };
    static constexpr std::array<WorkflowSource, 1> withoutList{{{kForkGuide, "# Contributing\n"}}};
    static constexpr std::array<PlantedBreach<WorkflowSample>, 7> breaches{
      {{{path, "name: Format\non: [pull_request_target]\njobs: {j: {steps: [{run: x}]}}\n", withoutRow},
        {kForkGuide, 3, "`Format` is missing"}},
       {{path, "name: Format\non: [pull_request_target]\njobs: {j: {steps: [{run: x}]}}\n", withoutList},
        {kForkGuide, 1, "`Format` is missing"}},
       // A workflow without a name goes by its path at GitHub.
       {{path, "on: {push: {}}\njobs: {j: {steps: [{run: x}]}}\n", withoutRow},
        {kForkGuide, 3, "`.github/workflows/format-check.yml` is missing"}},
       // It starts by hand, and all that starts then is left out with the job before it.
       {{path,
         R"(name: Format
on: [workflow_dispatch]
jobs:
  plan: {if: github.repository == 'Draiget/scfa-re' && inputs.all}
  play: {needs: plan}
)",
         withoutRow},
        {kForkGuide, 3, "`Format` is missing"}},
       {{path,
         R"(name: Format
on: {workflow_dispatch: {}}
jobs: {j: {if: github.repository == 'Draiget/scfa-re' || github.event_name == 'workflow_dispatch'}}
)",
         withFormat},
        {kForkGuide, 5, "`Format` can be started in a fork"}},
       {{{}, {}, withFormat}, {kForkGuide, 5, "`Format` can be started in a fork, or is no workflow"}},
       {{path, "name: Format\non: [pull_request_target]\njobs: {j: {steps: [{run: x}]}}\n", withoutReason},
        {kForkGuide, 3, "without a name or a reason"}}}
    };
    static constexpr std::array<WorkflowSample, 3> clean{
      {{path, "\"name\": 'Format'\n'on': push\njobs: {j: {steps: [{run: x}]}}\n", withFormat},
       {path,
        R"(name: Format
on: {workflow_dispatch: {}}
jobs: {j: {if: "github.repository == 'Draiget/scfa-re' && github.ref == 'x'"}}
)",
        withFormat},
       {path,
        R"(name: Format
on: {workflow_dispatch: {}}
jobs:
  here: {if: github.repository == 'Draiget/scfa-re'}
  report: {needs: here, if: always()}
)",
        withoutList}}
    };

    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
