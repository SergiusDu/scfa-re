// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks the checkout used by composite actions and their CMake scripts.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "../../core/evaluation.h"
#include "inputs.h"

namespace architecture_check
{
  struct WorkflowCompositeFolders
  {
    using Facts = WorkflowTree;
    static constexpr std::string_view id = "workflow-composite-folders";
    static constexpr auto action = ".github/actions/example/action.yml";
    static constexpr auto cmake = ".github/actions/example/run.cmake";
    static constexpr std::array<PlantedBreach<WorkflowSample>, 4> breaches{
      {{{action, "runs: {steps: [{run: 'cmake -P cmake/entry.cmake'}]}\n"}, {action, 1, "in the job's checkout"}},
       {{action, R"(runs:
  steps:
    - run: cd "$GITHUB_ACTION_PATH/../../.."
    - run: cmake -P cmake/launch/job-tools.cmake
)"},
        {action, 4, "job-tools.cmake"}},
       {{action,
         "runs: {steps: [{run: 'cd $GITHUB_ACTION_PATH/../../.. && cmake -P $GITHUB_ACTION_PATH/run.cmake'}]}\n"},
        {action, 1, "in the job's checkout"}},
       {{cmake, "set(out \"${CMAKE_CURRENT_SOURCE_DIR}/tmp\")\n"}, {cmake, 1, "takes the folder"}}}
    };
    static constexpr std::array<WorkflowSample, 3> clean{
      {{action, R"(runs:
  steps:
    - run: |
        cd "$GITHUB_ACTION_PATH/../../.."
        cmake -P cmake/entry.cmake
)"},
       {action,
        "runs: {steps: [{working-directory: '${{ github.action_path }}/../../..', run: 'cmake -P "
        "cmake/entry.cmake'}]}\n"},
       {cmake, "set(out \"$ENV{GITHUB_WORKSPACE}/tmp\")\n"}}
    };

    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
