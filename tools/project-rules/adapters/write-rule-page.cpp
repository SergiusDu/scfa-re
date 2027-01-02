// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Locates the policy inputs and supplies rule pages to the coverage comparison.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "write-rule-page.h"
#include "../core/ban-on-going-round.h"
#include "../families/inputs/registry.h"

#include "../families/build/facts.h"
#include "../families/selectors.h"
#include "ask-the-rules.h"
#include "../families/inputs/workflows/judge-workflows.h"
#include "../families/build/build-policy.h"
#include "../families/build/rule-page-reductions.h"
#include "../families/build/generated-edges.h"
#include "../families/documents/document-policy.h"
#include "../readers/read-build-text.h"
#include "../families/inputs/build/read-rule-page.h"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace architecture_check
{
  namespace
  {
    std::map<RuleChange, std::string> ReadReasons(
      const std::filesystem::path& file
    )
    {
      std::ifstream input(file, std::ios::binary);
      if (!input) {
        throw std::runtime_error("cannot read rule change rows");
      }
      const std::string text(std::istreambuf_iterator<char>(input), {});
      std::map<RuleChange, std::string> reasons;
      for (const auto& command : ReadCMake(kRules, text)) {
        if (command.name != "scfa_rule_change") {
          continue;
        }
        auto fields = FieldsOf(command, {"KIND", "DETAIL", "BECAUSE"});
        RuleChange change{command.At(0), Joined(fields["KIND"]), Joined(fields["DETAIL"])};
        const auto reason = Joined(fields["BECAUSE"]);
        if (
          change.rule.empty() || change.kind.empty() || change.detail.empty() || reason.empty() ||
          !reasons.emplace(std::move(change), reason).second
        ) {
          throw std::runtime_error("incomplete or duplicate scfa_rule_change at " + std::to_string(command.line));
        }
      }
      return reasons;
    }

  } // namespace

  std::string DescribeRulePage(
    const Tree& tree
  )
  {
    const auto rows = ReadRows(tree.texts);
    RulePage page;
    for (const auto& [name, row] : rows.rules) {
      page.rules.try_emplace(name);
    }
    for (const auto& family : RegisteredFamilies()) {
      family.describe(page, tree.texts);
    }
    for (const auto& [name, row] : rows.rules) {
      auto& entry = page.rules.at(name);
      if (entry.scopes.empty()) {
        entry.scopes.insert({"tree", "CMake runtime (" + row.home + ")"});
      }
      entry.scopes.insert({"rows", row.border});
    }
    for (const auto& [name, count] : RuleSampleCounts()) {
      auto& rule = page.rules.at(std::string(name));
      rule.plants = count.refused;
      rule.clean = count.clean;
    }
    const auto ids = RuleIds();
    for (const auto& check : ReadChecks(tree.texts)) {
      for (const auto& test : check.ruleTests) {
        if (
          const auto rule = page.rules.find(std::string(test.rule));
          test.breach && rule != page.rules.end() && !std::ranges::contains(ids, test.rule)
        ) {
          ++rule->second.plants;
        }
      }
    }
    for (const auto& exception : rows.exceptions) {
      ++page.rules.at(exception.rule).exceptions;
    }
    return PrintRulePage(page);
  }

  int CompareRulePages(
    const std::filesystem::path& root,
    std::istream& base,
    std::ostream& out
  )
  {
    const auto before = ReadRulePage(base);
    std::ifstream current(root / kRulePage);
    const auto now = ReadRulePage(current);
    const auto reasons = ReadReasons(root / kRules);
    const RuleReview review{before, now, reasons};
    Faults faults;
    RulePageRules::Judge([&](auto) -> const auto& {
      return review;
    }, faults);
    for (const auto& fault : faults) {
      out << fault.file << ':' << fault.line << ": " << fault.rule << ": " << fault.found << '\n'
          << "  What to do: " << fault.next << "\n  " << std::string(kNoWayRound) << '\n';
    }
    return faults.empty() ? 0 : 1;
  }
} // namespace architecture_check
