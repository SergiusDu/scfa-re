// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Encodes the rule page, with sets of input paths shared by their rules.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "read-rule-page.h"
#include "../../selectors.h"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace architecture_check
{
  namespace
  {
    constexpr auto kHeader = "SCFA-RULE-PAGE-3";

    void Expect(
      bool keep
    )
    {
      if (!keep) {
        throw std::runtime_error("invalid architecture rule page");
      }
    }

    std::string ReadText(
      std::istream& input
    )
    {
      std::string value;
      input >> std::ws;
      Expect(input.peek() == '"' && static_cast<bool>(input >> std::quoted(value)));
      return value;
    }

    std::size_t Count(
      std::istream& input
    )
    {
      std::size_t count = 0;
      Expect(static_cast<bool>(input >> count) && count <= 1'000'000);
      return count;
    }
  } // namespace

  static RulePage ReadLegacyPage(
    std::istream& input
  )
  {
    RulePage page;
    std::string kind;
    while (input >> kind && kind != "end") {
      const auto name = ReadText(input);
      if (kind == "inputs") {
        for (auto left = Count(input); left != 0; --left) {
          (void)ReadText(input);
        }
        continue;
      }
      Expect(kind == "rule");
      const auto [entry, fresh] = page.rules.try_emplace(name);
      Expect(fresh);
      (void)ReadText(input);
      auto scopes = Count(input);
      auto& rule = entry->second;
      rule.plants = Count(input);
      rule.exceptions = Count(input);
      while (scopes-- != 0) {
        auto type = ReadText(input);
        const auto domain = ReadText(input);
        const auto label = ReadText(input);
        (void)Count(input);
        if (type == "rows") {
          rule.scopes.insert({type, label});
        } else if (type == "runtime") {
          rule.scopes.insert({"tree", "CMake runtime (" + label + ")"});
        } else {
          rule.scopes.insert({type, DescribeInput(domain)});
        }
      }
      for (auto left = rule.plants + rule.exceptions; left != 0; --left) {
        (void)ReadText(input);
      }
    }
    Expect(kind == "end" && !(input >> kind) && input.eof() && !page.rules.empty());
    return page;
  }

  RulePage ReadRulePage(
    std::istream& input
  )
  {
    RulePage page;
    std::string header;
    Expect(static_cast<bool>(std::getline(input, header)));
    if (header == "SCFA-RULE-PAGE-1") {
      return ReadLegacyPage(input);
    }
    const bool hasCleanCounts = header == kHeader;
    Expect(hasCleanCounts || header == "SCFA-RULE-PAGE-2");
    for (std::string line; std::getline(input, line);) {
      std::istringstream row(line);
      std::string id;
      std::string kind;
      Expect(static_cast<bool>(row >> id >> kind) && (kind == "file" || kind == "tree"));
      const auto [entry, fresh] = page.rules.try_emplace(id);
      Expect(fresh);
      auto& rule = entry->second;
      rule.plants = Count(row);
      rule.exceptions = Count(row);
      if (hasCleanCounts) {
        rule.clean = Count(row);
      }
      while (row >> std::ws && row.peek() != std::char_traits<char>::eof()) {
        const auto part = ReadText(row);
        const auto at = part.find(' ');
        Expect(at != std::string::npos);
        const auto type = part.substr(0, at);
        Expect(type == "file" || type == "tree" || type == "rows");
        Expect(rule.scopes.insert({type, part.substr(at + 1)}).second);
      }
      Expect(!rule.scopes.empty());
    }
    Expect(input.eof() && !page.rules.empty());
    return page;
  }

  std::string PrintRulePage(
    const RulePage& page
  )
  {
    std::ostringstream out;
    out << kHeader << '\n';
    for (const auto& [name, rule] : page.rules) {
      const bool tree = std::ranges::any_of(rule.scopes, [](const auto& scope) {
        return scope.kind == "tree";
      });
      out << name << ' ' << (tree ? "tree" : "file") << ' ' << rule.plants << ' ' << rule.exceptions << ' '
          << rule.clean;
      for (const auto& scope : rule.scopes) {
        out << ' ' << std::quoted(scope.kind + " " + scope.input);
      }
      out << '\n';
    }
    return out.str();
  }
} // namespace architecture_check
