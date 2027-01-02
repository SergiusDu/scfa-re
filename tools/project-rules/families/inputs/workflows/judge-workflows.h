// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Projects workflow text and provides facts to the workflow policy.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "../../workflows/policy.h"
#include "workflow-input.h"

#include <algorithm>
#include <functional>

namespace architecture_check
{
  struct WorkflowReaders
  {
    std::function<std::expected<WorkflowFile, Fault>(std::string_view, std::string_view, WorkflowKind)> workflow;
    std::function<WorkflowRun(std::string_view, std::string_view)> script;
    std::function<std::vector<std::string>(std::string_view)> attributes;
    std::function<ForkGuide(std::string_view)> forkGuide;
  };

  inline constexpr auto kWorkflowRuleIds = [] {
    std::array<std::string_view, WorkflowRules::ids.size() + 1> ids{kWorkflowSyntax};
    std::ranges::copy(WorkflowRules::ids, ids.begin() + 1);
    return ids;
  }();

  void JudgeWorkflows(
    const Texts& texts,
    const std::set<std::string>& names,
    const std::map<std::string, Commands>& cmake,
    const std::function<void(const WorkflowFile&, Faults&)>& judgeFile,
    Faults& faults,
    const WorkflowReaders& readers
  );
  std::vector<SampleResult> CheckWorkflowSamples();
} // namespace architecture_check
