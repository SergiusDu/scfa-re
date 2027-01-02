// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Checks reductions of rule protection against the merge-base page.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "rule-page-reductions.h"

namespace architecture_check
{
  void GuardRulePage::Judge(
    const Facts& review,
    Faults& faults
  )
  {
    for (const auto& [id, before] : review.base.rules) {
      const auto tell = [&](const std::string& kind, const std::string& detail) {
        if (!review.reasons.contains({id, kind, detail})) {
          faults.push_back(
            {std::string(GuardRulePage::id),
             kRulePage,
             1,
             kind,
             id + ": " + kind + ": " + detail,
             "Restore protection or name this exact change in scfa_rule_change"}
          );
        }
      };
      const auto after = review.now.rules.find(id);
      if (after == review.now.rules.end()) {
        tell("rule removed", id);
        continue;
      }
      for (const auto& scope : before.scopes) {
        if (!after->second.scopes.contains(scope)) {
          tell("scope narrowed", scope.kind + " " + scope.input);
        }
      }
      if (after->second.plants < before.plants) {
        tell("plant removed", std::to_string(before.plants) + " -> " + std::to_string(after->second.plants));
      }
      if (after->second.exceptions > before.exceptions) {
        tell("exception added", std::to_string(before.exceptions) + " -> " + std::to_string(after->second.exceptions));
      }
    }
    for (const auto& [id, now] : review.now.rules) {
      if (!review.base.rules.contains(id) && now.exceptions != 0) {
        const auto detail = "0 -> " + std::to_string(now.exceptions);
        if (!review.reasons.contains({id, "exception added", detail})) {
          faults.push_back(
            {std::string(GuardRulePage::id),
             kRulePage,
             1,
             "exception added",
             id + ": exception added: " + detail,
             "Remove the exceptions or name this exact change in scfa_rule_change"}
          );
        }
      }
    }
  }
} // namespace architecture_check
