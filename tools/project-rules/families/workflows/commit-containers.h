// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks container selection when a workflow builds a chosen checkout.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "../../core/evaluation.h"
#include "inputs.h"

namespace architecture_check
{
  struct WorkflowCommitContainers
  {
    using Facts = WorkflowTree;
    static constexpr std::string_view id = "workflow-chosen-containers";
    static constexpr auto path = ".github/workflows/replay.yml";
    static constexpr std::array<PlantedBreach<WorkflowSample>, 2> breaches{
      {{{path, R"(jobs:
  j:
    container: ubuntu:22.04
    steps: [{uses: '$/.github/actions/tools', with: {commit: '${{ inputs.ref }}'}}]
)"},
        {path, 3, "container of the workflow"}},
       {{path,
         R"(jobs: {j: {container: {image: 'ubuntu:22.04'}, steps: [{uses: '$/.github/actions/tools', with: {commit: '${{ inputs.ref }}'}}]}}
)"},
        {path, 1, "container of the workflow"}}}
    };
    static constexpr std::array<WorkflowSample, 2> clean{
      {{path,
        R"(jobs: {j: {container: '${{ needs.plan.outputs.linux-image }}', steps: [{uses: '$/.github/actions/tools', with: {commit: '${{ inputs.ref }}'}}]}}
)"},
       {path, "jobs: {j: {container: 'ubuntu:22.04', steps: [{name: 'historically inputs.ref', run: 'true'}]}}\n"}}
    };
    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
