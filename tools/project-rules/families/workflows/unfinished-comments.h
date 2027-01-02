// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks that unfinished work in workflow and action comments has an issue.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "../../core/evaluation.h"
#include "inputs.h"

namespace architecture_check
{
  struct WorkflowUnfinishedComments
  {
    using Facts = WorkflowFile;
    static constexpr auto id = "workflow-unfinished-comments";
    static constexpr auto path = ".github/workflows/check.yml";
    static constexpr std::array<PlantedBreach<WorkflowSample>, 3> breaches{
      {{{path, "on: [push]\n# a hack\n"}, {path, 2, "no issue is named"}},
       {{path, "on: [push] # TODO verify the other systems\n"}, {path, 1, "no issue is named"}},
       {{path, R"(jobs:
  j:
    steps:
      - run: |
          # FIXME in the script
          true
)"},
        {path, 5, "no issue is named"}}}
    };
    static constexpr std::array<WorkflowSample, 3> clean{
      {{path, "on: [push]\n# a hack\n# https://example.com/issues/5\n"},
       {path, "name: 'text # a hack'\n"},
       {path, R"(jobs:
  j:
    steps:
      - run: |
          echo '# a hack'
)"}}
    };
    static void Judge(const Facts& file, Faults& faults);
  };
} // namespace architecture_check
