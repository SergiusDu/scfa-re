// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Gives the rule for the letters of an include its sources, rows and samples.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#letters-of-an-include
#include "judge-include-capitals.h"

#include "../../../readers/find-source-uses.h"
#include "../../../readers/read-build-text.h"
#include "../registry.h"

namespace architecture_check
{
  namespace
  {
    std::vector<CapitalHeader> ReadCapitalHeaders(
      std::span<const Command> commands
    )
    {
      std::vector<CapitalHeader> rows;
      for (const auto& command : commands) {
        if (command.name == "scfa_capital_header") {
          rows.push_back({command.At(0), command.At(1), command.line});
        }
      }
      return rows;
    }

    std::vector<SampleResult> CheckIncludeSamples()
    {
      return IncludeRules::CheckSamples([](const IncludeSample& sample, const auto& visit) {
        const std::string file(sample.file);
        std::set<std::string> names{file};
        if (!sample.other.empty()) {
          names.emplace(sample.other);
        }
        std::map<std::string, CapitalIncludes> files;
        if (selection::includingSources(file)) {
          files.emplace(file, ReadSourceUses(file, sample.text).capitals);
        }
        const auto rows = ReadCapitalHeaders(ReadCMake(kCapitalHeaders, std::string(sample.rows)));
        visit(IncludeFacts{names, files, rows});
      });
    }

    void DescribeIncludes(
      RulePage& page,
      const Texts&
    )
    {
      page.rules.at(std::string(IncludeCapitals::id))
        .scopes.insert({"tree", selection::includingSources.Describe() + " + rows of " + kCapitalHeaders});
    }
  } // namespace

  void JudgeIncludeCapitals(
    const Tree& tree,
    std::span<const Command> rows,
    Faults& faults
  )
  {
    const auto outside = ReadCapitalHeaders(rows);
    const IncludeFacts facts{tree.names, tree.capitalIncludes, outside};
    IncludeRules::JudgeTrees([&](auto) -> const auto& {
      return facts;
    }, faults);
  }

  RuleFamily RegisterIncludes()
  {
    return {IncludeRules::ids, CheckIncludeSamples, DescribeIncludes};
  }
} // namespace architecture_check
