// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Selects the project’s workflow and script inputs.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../../../readers/read-workflow.h"

namespace architecture_check
{
  std::optional<WorkflowKind> ClassifyWorkflow(std::string_view path);

  bool IsWorkflowScriptSource(std::string_view path);

  inline WorkflowEntrySources ReadWorkflowEntrySources(
    const auto& sources,
    const auto& readScript
  )
  {
    WorkflowEntrySources entry;
    for (const auto& [path, bytes] : sources) {
      if (IsWorkflowScriptSource(path)) {
        entry.scriptPaths.emplace(path);
        if (std::string_view(path).ends_with(".sh")) {
          entry.scripts.emplace(path, readScript(path, bytes));
        }
      }
      if (std::string_view(path).starts_with("launch/")) {
        entry.launchers.emplace(path);
      }
    }
    return entry;
  }

  inline WorkflowEntrySources ReadWorkflowEntrySources(
    const auto& sources
  )
  {
    return ReadWorkflowEntrySources(sources, [](std::string_view path, std::string_view bytes) {
      return ReadWorkflowRun(path, {std::string(bytes), 1, 1});
    });
  }
} // namespace architecture_check
