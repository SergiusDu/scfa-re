// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Requires a reason on each local linter suppression in workflow comments.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "../../core/evaluation.h"
#include "inputs.h"

namespace architecture_check
{
  struct WorkflowSuppressions
  {
    using Facts = WorkflowFile;
    static constexpr std::string_view id = "workflow-suppression-reasons";
    static constexpr auto path = ".github/workflows/lint.yml";
    static constexpr std::array<PlantedBreach<WorkflowSample>, 3> breaches{
      {{{path, "on: [push]\n# zizmor: ignore[unpinned-uses]\n"}, {path, 2, "without the reason"}},
       {{path, "on: [push] # zizmor: ignore[unpinned-uses] #          \n"}, {path, 1, "without the reason"}},
       {{path, R"(jobs:
  j:
    steps:
      - run: |
          # shellcheck disable=SC2086
          true
)"},
        {path, 5, "without the reason"}}}
    };
    static constexpr std::array<WorkflowSample, 3> clean{
      {{path, "on: [push] # zizmor: ignore[unpinned-uses] # the version is checked by a digest\n"},
       {path, "name: 'text # zizmor: ignore[unpinned-uses]'\n"},
       {path, "name: discussion of the noqa spelling\n"}}
    };

    static void Judge(const Facts& file, Faults& faults);
  };
} // namespace architecture_check
