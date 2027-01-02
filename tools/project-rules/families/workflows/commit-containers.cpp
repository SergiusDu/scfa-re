// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks that the container image is resolved from the checkout being built.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "commit-containers.h"

#include "tool-rows.h"

namespace architecture_check
{
  namespace
  {
    bool Asks(
      const WorkflowExpression& expression
    )
    {
      bool found = false;
      VisitExpression(expression, [&](const WorkflowExpression& part) {
        found |= IsOf(part, "inputs.ref") || IsOf(part, "github.event.inputs.ref");
      });
      return found;
    }

    bool Asks(
      const std::optional<WorkflowCondition>& condition
    )
    {
      return condition && Asks(condition->expression);
    }

    bool Asks(
      const WorkflowExpressionUses& uses
    )
    {
      return std::ranges::any_of(uses, [](const WorkflowExpressionUse& use) {
        return Asks(use.expression);
      });
    }
  } // namespace

  void WorkflowCommitContainers::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    const auto rows = WorkflowToolRows(tree);
    for (const auto& file : tree.files) {
      bool chosen = Asks(file.expressions);
      for (const auto& job : file.jobs) {
        chosen |= Asks(job.condition) || Asks(job.expressions);
      }
      VisitWorkflowSteps(file, [&](const WorkflowStep& step) {
        chosen |= Asks(step.condition);
      });
      if (!chosen)
        continue;
      for (const auto& job : file.jobs) {
        if (!job.container || !job.container->image)
          continue;
        const auto& image = *job.container->image;
        if (
          !image.text.starts_with("${{") && !image.text.empty() &&
          !WorkflowMayWrite(rows, file.path, "container: " + image.text)
        ) {
          faults.push_back(
            {std::string(id),
             file.path,
             image.line,
             {},
             "inputs.ref is built in the container of the workflow's own commit",
             "Resolve the image from the chosen checkout in an earlier job"}
          );
        }
      }
    }
  }
} // namespace architecture_check
