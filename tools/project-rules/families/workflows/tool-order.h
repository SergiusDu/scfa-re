// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Requires the job's tools to be installed before it calls them.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "../../core/evaluation.h"
#include "inputs.h"

namespace architecture_check
{
  struct WorkflowToolOrder
  {
    using Facts = WorkflowFile;
    static constexpr std::string_view id = "workflow-tool-order";
    static constexpr auto path = ".github/workflows/order.yml";
    static constexpr std::array<PlantedBreach<WorkflowSample>, 7> breaches{
      {{{path, "jobs: {j: {steps: [{run: 'cmake -P x.cmake'}]}}\n"}, {path, 1, "calls cmake before"}},
       {{path, "jobs: {j: {steps: [{run: 'git fetch && ctest'}]}}\n"}, {path, 1, "calls ctest before"}},
       {{path, "jobs: {j: {steps: [{run: 'x=$(python3 -c 1)'}]}}\n"}, {path, 1, "calls python3 before"}},
       {{path, "jobs: {j: {steps: [{run: 'sh ./scfa check'}]}}\n"}, {path, 1, "calls scfa before"}},
       {{path, "jobs: {j: {steps: [{run: 'ninja -C b'}, {uses: '$/.github/actions/tools'}]}}\n"},
        {path, 1, "calls ninja before"}},
       {{path, "jobs: {a: {steps: [{uses: '$/.github/actions/tools'}]}, b: {steps: [{run: 'cmake -P x.cmake'}]}}\n"},
        {path, 1, "calls cmake before"}},
       {{path, "jobs: {j: {steps: [{run: 'echo tools/linux/toolchain.sh'}, {run: 'cmake -P x.cmake'}]}}\n"},
        {path, 1, "calls cmake before"}}}
    };
    static constexpr std::array<WorkflowSample, 3> clean{
      {{path, "jobs: {j: {steps: [{uses: '$/.github/actions/tools'}, {run: 'cmake -P x.cmake'}]}}\n"},
       {path, R"(jobs:
  a:
    steps:
      - &install
        run: bash tools/linux/toolchain.sh
      - run: cmake -P x.cmake
  b:
    steps:
      - *install
      - run: cmake -P x.cmake
)"},
       {path, "jobs: {j: {steps: [{name: 'cmake and ninja', run: 'echo cmake runs a build'}]}}\n"}}
    };
    static void Judge(const Facts& file, Faults& faults);
  };
} // namespace architecture_check
