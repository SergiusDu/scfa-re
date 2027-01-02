// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks linter directives on YAML and embedded shell comments.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "suppressions.h"

namespace architecture_check
{
  namespace
  {
    std::string_view WithoutSpace(
      std::string_view text
    )
    {
      const auto at = text.find_first_not_of(" \t\r");
      return at == text.npos ? std::string_view{} : text.substr(at);
    }
  } // namespace

  void WorkflowSuppressions::Judge(
    const Facts& file,
    Faults& faults
  )
  {
    VisitWorkflowCommentGroups(file, [&](const std::vector<WorkflowComment>& comments) {
      constexpr std::array directives{"shellcheck disable=", "noqa", "zizmor:"};
      for (const auto& comment : comments) {
        const auto text = WithoutSpace(comment.text);
        const auto directive = std::ranges::find_if(directives, [&](std::string_view prefix) {
          return text.starts_with(prefix);
        });
        if (
          directive == directives.end() ||
          (*directive == std::string_view("zizmor:") && !WithoutSpace(text.substr(7)).starts_with("ignore"))
        ) {
          continue;
        }
        const auto hash = text.find('#');
        if (hash == text.npos || WithoutSpace(text.substr(hash + 1)).size() < 8) {
          faults.push_back(
            {std::string(id),
             file.path,
             comment.line,
             {},
             "a check is switched off here without the reason",
             "Put the reason behind another #"}
          );
        }
      }
    });
  }
} // namespace architecture_check
