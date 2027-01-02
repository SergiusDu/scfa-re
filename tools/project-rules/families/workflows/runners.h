// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Reads literal runner labels and the matrix values selected by runs-on.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "../../facts/workflow-document.h"

namespace architecture_check
{
  inline void VisitWorkflowRunnerLabels(
    const WorkflowJob& job,
    const auto& visit
  )
  {
    if (!job.runner || !job.runner->labels)
      return;
    for (const auto& label : job.runner->labels->value) {
      auto expression = std::string_view(label.text);
      if (!expression.starts_with("${{") || !expression.ends_with("}}")) {
        visit(label);
        continue;
      }
      expression.remove_prefix(3);
      expression.remove_suffix(2);
      const auto first = expression.find_first_not_of(" \t");
      if (first == expression.npos)
        continue;
      expression = expression.substr(first, expression.find_last_not_of(" \t") - first + 1);
      if (!expression.starts_with("matrix."))
        continue;
      expression.remove_prefix(7);
      if (const auto axis = job.matrix.find(expression); axis != job.matrix.end()) {
        std::ranges::for_each(axis->second.value, visit);
      }
      for (const auto& item : job.matrixIncludes) {
        if (const auto added = item.value.find(expression); added != item.value.end()) {
          visit(added->second);
        }
      }
    }
  }
} // namespace architecture_check
