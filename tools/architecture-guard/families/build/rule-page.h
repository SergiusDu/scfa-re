// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Checks reductions of rule protection against the merge-base page.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../../core/evaluation.h"
#include "../../facts/rule-page.h"

namespace architecture_check
{
  inline constexpr auto kRulePage = "docs/development/build/ARCHITECTURE_RULES.txt";

  struct GuardRulePage
  {
    using Facts = RuleReview;
    static constexpr std::string_view id = "rule-coverage";
    static constexpr std::string_view scope = "comparison with the merge-base rule page";

    struct Sample
    {
      std::string_view change;
      bool justified;

      void Check(
        const auto& visit
      ) const
      {
        RulePage base;
        base.rules["fixture"] = {{{"file", "example/** + other/**"}}, 2, 1};
        auto now = base;
        auto& entry = now.rules.at("fixture");
        std::string detail;
        if (change == "rule removed") {
          now.rules.clear();
          detail = "fixture";
        } else if (change == "scope narrowed") {
          entry.scopes = {{"file", "example/**"}};
          detail = "file example/** + other/**";
        } else if (change == "plant removed") {
          --entry.plants;
          detail = "2 -> 1";
        } else if (change == "exception added") {
          ++entry.exceptions;
          detail = "1 -> 2";
        }
        std::map<RuleChange, std::string> reasons;
        if (justified) {
          reasons.emplace(RuleChange{"fixture", std::string(change), detail}, "one fixture explains the change");
        }
        visit(RuleReview{base, now, reasons});
      }
    };

    static constexpr std::array breaches{
      PlantedBreach<Sample>{{"rule removed", false}, {kRulePage, 1, "rule removed"}},
      PlantedBreach<Sample>{{"scope narrowed", false}, {kRulePage, 1, "scope narrowed"}},
      PlantedBreach<Sample>{{"plant removed", false}, {kRulePage, 1, "plant removed"}},
      PlantedBreach<Sample>{{"exception added", false}, {kRulePage, 1, "exception added"}}
    };
    static constexpr std::array clean{Sample{"", false}, Sample{"scope narrowed", true}};

    static void Judge(const Facts& review, Faults& faults);
  };

  using RulePageRules = RuleList<TreeRule<GuardRulePage>>;
} // namespace architecture_check
