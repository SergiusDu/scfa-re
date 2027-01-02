// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Holds the rows of the guide against the workflows.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#conditions-of-workflows

#include "fork-guide.h"

#include "job-starts.h"

namespace architecture_check
{
  void WorkflowForkGuide::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    const auto tell = [&](int line, std::string found, const char* next) {
      faults.push_back({std::string(id), std::string(kForkGuide), line, {}, std::move(found), next});
    };
    constexpr std::string_view byHand = "workflow_dispatch";
    std::set<std::string, std::less<>> closed;
    for (const auto& file : tree.files) {
      const bool starts = TriggerOf(file, byHand) && std::ranges::any_of(file.jobs, [&](const WorkflowJob& job) {
        return CanStart(file, job, {.here = false, .event = byHand});
      });
      if (file.kind == WorkflowKind::Workflow && !starts) {
        closed.insert(file.name && !file.name->text.empty() ? file.name->text : file.path);
      }
    }
    for (const auto& row : tree.forkGuide.rows) {
      if (row.text.empty()) {
        tell(row.line, "a row without a name or a reason", "Write it as `- **name**: reason`");
      } else if (closed.erase(row.text) == 0) {
        tell(
          row.line,
          "`" + row.text + "` can be started in a fork, or is no workflow, or has a row already",
          "Take the row out"
        );
      }
    }
    for (const auto& name : closed) {
      tell(
        tree.forkGuide.line,
        "`" + name + "` is missing in the list of what a fork cannot start",
        "Add its name and reason"
      );
    }
  }
} // namespace architecture_check
