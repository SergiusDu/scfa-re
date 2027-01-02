// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// A run that somebody starts for a branch builds that branch, unless they write another commit.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "../../core/evaluation.h"
#include "inputs.h"

namespace architecture_check
{
  struct WorkflowBranchInput
  {
    using Facts = WorkflowFile;
    static constexpr std::string_view id = "workflow-branch-input";
    static constexpr auto path = ".github/workflows/replay-parity.yml";
    static constexpr std::array<PlantedBreach<WorkflowSample>, 13> breaches{
      {{{path, R"(on:
  workflow_dispatch:
    inputs:
      ref:
        description: Empty, it is the branch that the run is started for
        default: master
jobs: {j: {steps: [{uses: 'actions/checkout@ref', with: {ref: '${{ inputs.ref || github.sha }}'}}]}}
)"},
        {path, 6, "the input `ref` has the default `master`"}},
       {{path, R"(on: {workflow_call: {inputs: {"Ref": {'default': "master", type: string}}}}
jobs: {j: {steps: [{run: x, env: {REF: "${{ inputs['ref'] || github.sha }}"}}]}}
)"},
        {path, 1, "the input `ref` has the default `master`"}},
       {{path, R"(jobs:
  j:
    steps:
      - uses: actions/checkout@ref
        with:
          ref: ${{ inputs.ref }}
)"},
        {path, 6, "without `inputs.ref` it is not the commit of the run"}},
       {{path, R"(jobs: {j: {steps: [{uses: 'actions/checkout@ref', 'with': {"ref": '${{ inputs.other }}'}}]}}
)"},
        {path, 1, "without `inputs.other`"}},
       {{path, R"(jobs:
  j:
    steps:
      - uses: actions/checkout@ref
        with:
          ref: >-
            ${{ inputs.ref }}
)"},
        {path, 6, "without `inputs.ref`"}},
       {{path, R"(jobs:
  j:
    env: {COMMIT: &chosen '${{ github.event.inputs.ref }}'}
    steps:
      - {run: x, env: {REF: *chosen}}
)"},
        {path, 5, "without `github.event.inputs.ref`"}},
       {{path, R"(jobs: {j: {steps: [{run: x, env: {REF: "${{ inputs.ref || 'master' }}"}}]}}
)"},
        {path, 1, "without `inputs.ref`"}},
       {{path, R"(jobs: {j: {steps: [{run: x, env: {REF: "${{ inputs.ref || 'master' || github.sha }}"}}]}}
)"},
        {path, 1, "without `inputs.ref`"}},
       {{path, R"(jobs: {j: {steps: [{run: x, env: {REF: "${{ github.sha || inputs.ref }}"}}]}}
)"},
        {path, 1, "without `inputs.ref`"}},
       {{path, R"(jobs: {j: {steps: [{run: x, env: {REF: "refs/heads/${{ inputs.ref || github.sha }}"}}]}}
)"},
        {path, 1, "without `inputs.ref`"}},
       {{path, R"(jobs: {j: {steps: [{run: x, env: {REF: "${{ inputs[matrix.name] || github.sha }}"}}]}}
)"},
        {path, 1, "without `inputs[matrix.name]`"}},
       {{path, R"(jobs:
  j:
    steps:
      - run: x
        env:
          REF: ${{ inputs.ref || github.sha }}
          LABEL: ${{ inputs.ref || 'master' }}
)"},
        {path, 7, "names `master` by itself"}},
       {{path, R"(run-name: "Parity of ${{ inputs.ref||('master') }}"
jobs: {j: {uses: './.github/workflows/build.yml', with: {ref: '${{ inputs.ref || github.sha }}'}}}
)"},
        {path, 1, "names `master` by itself"}}}
    };
    static constexpr std::array<WorkflowSample, 3> clean{
      {{path, R"(on:
  workflow_dispatch:
    inputs:
      ref: {description: "Empty, it is the branch that the run is started for", default: ''}
      set: {type: choice, default: nightly}
run-name: Parity of ${{ inputs.ref || github.ref_name }}
jobs:
  j:
    # ref: ${{ inputs.ref }} would take nothing.
    outputs: {ref: '${{ steps.commit.outputs.sha }}'}
    steps:
      - {uses: 'actions/checkout@ref', with: {ref: '${{ github.event.pull_request.head.sha || inputs.ref || github.sha }}'}}
      - {run: x, env: {REF: "${{ (inputs.ref||github.sha) }}", SET: "${{ inputs.set || 'nightly' }}"}}
      - {uses: 'actions/checkout@ref', with: {ref: "${{ needs.plan.outputs.sha || 'master' }}"}}
)"},
       {path, R"(on: {workflow_dispatch: {inputs: {ref: {default: master}}}}
jobs: {j: {steps: [{run: "echo 'ref: ${{ inputs.ref }}'"}]}}
)"},
       {path, "jobs: {j: {steps: [{uses: 'actions/checkout@ref', with: {ref: 'inputs.ref'}}]}}\n"}}
    };

    static void Judge(const Facts& file, Faults& faults);
  };
} // namespace architecture_check
