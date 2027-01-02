// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Supplies the same workflow facts to the checker and the policy's samples.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "../families/workflows/places.h"
#include "findings-between-checks.h"
#include "../facts/workflow-starts.h"
#include "../families/inputs/workflows/read-workflow-starts.h"
#include "../readers/read-cache-stores.h"
#include "../readers/read-workflow.h"

namespace architecture_check
{
  std::expected<WorkflowFile, Fault> Generation::Workflow(
    std::string_view name,
    std::string_view text,
    WorkflowKind kind
  )
  {
    if (store_.empty()) {
      return ReadWorkflow(name, text, kind);
    }
    auto& source = data_.sources.find(name)->second;
    if (source.workflow) {
      return *source.workflow;
    }
    if (source.workflowFault) {
      return std::unexpected(*source.workflowFault);
    }
    auto facts = ReadWorkflow(name, text, kind);
    if (facts) {
      source.workflow = *facts;
    } else {
      source.workflowFault = facts.error();
    }
    source.encoded = {};
    dirty_ = true;
    return facts;
  }

  WorkflowRun Generation::WorkflowScript(
    std::string_view name,
    std::string_view text
  )
  {
    if (store_.empty()) {
      return ReadWorkflowRun(name, {std::string(text), 1, 1});
    }
    auto& source = data_.sources.find(name)->second;
    if (!source.workflowScript) {
      source.workflowScript = ReadWorkflowRun(name, {std::string(text), 1, 1});
      source.encoded = {};
      dirty_ = true;
    }
    return *source.workflowScript;
  }

  std::vector<std::string> Generation::CacheLineEndings(
    std::string_view text
  )
  {
    if (store_.empty()) {
      return ReadCacheLineEndings(text);
    }
    auto& source = data_.sources.find(kCacheAttributes)->second;
    if (!source.cacheLineEndings) {
      source.cacheLineEndings = ReadCacheLineEndings(text);
      source.encoded = {};
      dirty_ = true;
    }
    return *source.cacheLineEndings;
  }

  ForkGuide Generation::WorkflowForkGuide(
    std::string_view text
  )
  {
    if (store_.empty()) {
      return ReadForkGuide(text);
    }
    auto& source = data_.sources.find(kForkGuide)->second;
    if (!source.forkGuide) {
      source.forkGuide = ReadForkGuide(text);
      source.encoded = {};
      dirty_ = true;
    }
    return *source.forkGuide;
  }
} // namespace architecture_check
