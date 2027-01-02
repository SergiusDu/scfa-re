// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Identifies workflow documents, composite actions and their script inputs.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#include "workflow-input.h"

#include "../../selectors.h"

namespace architecture_check
{
  std::optional<WorkflowKind> ClassifyWorkflow(
    std::string_view path
  )
  {
    if (selection::FileInput<WorkflowFile>::documents(path)) {
      return WorkflowKind::Workflow;
    }
    if (selection::FileInput<WorkflowFile>::actions(path)) {
      return WorkflowKind::Action;
    }
    return std::nullopt;
  }

  bool IsWorkflowScriptSource(
    std::string_view path
  )
  {
    static_assert(selection::workflowScripts("src/sources.cmake"), "a workflow names the lists of sources as well");
    return selection::workflowScripts(path);
  }
} // namespace architecture_check
