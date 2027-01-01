// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks network retries in executable workflow steps.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "../../core/evaluation.h"
#include "inputs.h"

namespace architecture_check
{
  struct WorkflowDownloadRetries
  {
    using Facts = WorkflowFile;
    static constexpr std::string_view id = "workflow-download-retries";
    static constexpr auto file = ".github/workflows/download.yml";
    static constexpr std::array<PlantedBreach<WorkflowSample>, 4> breaches{
      {{{file, "jobs: {j: {steps: [{run: 'curl -fsSL -o x https://a.b/c'}]}}\n"}, {file, 1, "retry"}},
       {{file, "jobs: {j: {steps: [{run: 'Invoke-WebRequest https://a.b/c -OutFile x'}]}}\n"}, {file, 1, "retry"}},
       {{file, "jobs: {j: {steps: [{run: 'curl --retry 4 --retry-all-errors --retry 0 https://a.b/c'}]}}\n"},
        {file, 1, "retry"}},
       {{file, "jobs: {j: {steps: [{run: 'curl.exe --retry 3 https://a.b/c'}]}}\n"}, {file, 1, "retry"}}}
    };
    static constexpr std::array<WorkflowSample, 4> clean{
      {{file, "jobs: {j: {steps: [{run: 'curl -fsSL --retry 5 --retry-all-errors https://a.b/c'}]}}\n"},
       {file, "jobs: {j: {steps: [{run: 'curl http://127.0.0.1:8080/data'}]}}\n"},
       {file, "jobs: {j: {steps: [{run: 'echo curl -fsSL https://a.b/c'}]}}\n"},
       {file, "jobs: {j: {steps: [{run: 'apt-get install curl'}]}}\n"}}
    };

    static void Judge(const Facts& file, Faults& faults);
  };
} // namespace architecture_check
