// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Requires a job to fetch the repository before it starts a file of it.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "../../core/evaluation.h"
#include "inputs.h"

namespace architecture_check
{
  struct WorkflowStartBeforeCheckout
  {
    using Facts = WorkflowFile;
    static constexpr std::string_view id = "workflow-start-before-checkout";
    static constexpr auto path = ".github/workflows/start.yml";
    static constexpr std::array<PlantedBreach<WorkflowSample>, 8> breaches{
      {{{path, "jobs: {j: {steps: [{run: 'bash .github/scripts/raise-tools.sh'}]}}\n"},
        {path, 1, "starts .github/scripts/raise-tools.sh before"}},
       {{path, "jobs: {j: {steps: [{run: 'node .github/scripts/commit-lint.js \"$TITLE\"'}]}}\n"},
        {path, 1, "starts .github/scripts/commit-lint.js before"}},
       {{path, "jobs: {j: {steps: [{run: 'cmake -DPROVE=ON -P cmake/launch/check-files.cmake'}]}}\n"},
        {path, 1, "starts cmake/launch/check-files.cmake before"}},
       {{path, "jobs: {j: {steps: [{run: './scfa check docs'}]}}\n"}, {path, 1, "starts scfa before"}},
       {{path, "jobs: {j: {steps: [{run: 'cd . && ./scfa check docs'}]}}\n"}, {path, 1, "starts scfa before"}},
       {{path, "jobs: {j: {steps: [{run: 'pwsh -NoProfile -File tools/x.ps1'}]}}\n"},
        {path, 1, "starts tools/x.ps1 before"}},
       {{path, "jobs: {j: {steps: [{run: './scfa check docs'}, {uses: 'actions/checkout@v6'}]}}\n"},
        {path, 1, "starts scfa before"}},
       {{path, "jobs: {a: {steps: [{uses: 'actions/checkout@v6'}]}, b: {steps: [{run: 'bash tools/x.sh'}]}}\n"},
        {path, 1, "starts tools/x.sh before"}}}
    };
    static constexpr std::array<WorkflowSample, 5> clean{
      {{path, "jobs: {j: {steps: [{uses: 'actions/checkout@v6'}, {run: './scfa check docs'}]}}\n"},
       {path, R"(jobs:
  a:
    steps:
      - &checkout
        uses: actions/checkout@v6
      - run: bash tools/x.sh
  b:
    steps:
      - *checkout
      - run: bash tools/x.sh
)"},
       {path, "jobs: {j: {steps: [{run: 'gh attestation verify x --signer-workflow .github/workflows/docs.yml'}]}}\n"},
       {path, "jobs: {j: {steps: [{run: 'bash built/elsewhere.sh'}]}}\n"},
       {path, "jobs: {j: {steps: [{run: 'echo bash tools/x.sh'}]}}\n"}}
    };

    static void Judge(const Facts& file, Faults& faults);
  };
} // namespace architecture_check
