// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The namespace-scope types and the rule cases declared in C++ test bodies.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "read-build-text.h"

namespace architecture_check
{
  std::vector<Name> ReadCppTypes(
    const std::span<const Name> tokens
  )
  {
    std::vector<Name> types;
    std::vector<bool> scopes;
    std::size_t local = 0;
    bool namespc = false;
    for (std::size_t at = 0; at < tokens.size(); ++at) {
      const auto word = tokens[at].text;
      if (word == "namespace") {
        namespc = true;
      } else if (word == "{") {
        scopes.push_back(!namespc);
        local += !namespc;
        namespc = false;
      } else if (word == "}" && !scopes.empty()) {
        local -= scopes.back();
        scopes.pop_back();
      } else if (word == ";") {
        namespc = false;
      } else if (local == 0 && at + 2 < tokens.size()) {
        const auto& name = tokens[at + 1];
        const auto next = tokens[at + 2].text;
        const bool record = word == "struct" || word == "class" || word == "union" || word == "enum";
        if ((record && (next == "{" || next == ":" || next == "final")) || (word == "using" && next == "=")) {
          types.push_back(name);
        }
      }
    }
    return types;
  }

  std::vector<RuleTest> ReadRuleTests(
    const std::span<const Name> tokens,
    std::vector<Name>* earlyReturns
  )
  {
    std::vector<RuleTest> tests;
    const Name* returned = nullptr;
    std::size_t depth = 0;
    for (std::size_t at = 0; at < tokens.size(); ++at) {
      const auto word = tokens[at].text;
      if (depth == 0) {
        if (
          word == "TEST" && at + 6 < tokens.size() && tokens[at + 1].text == "(" && tokens[at + 3].text == "," &&
          tokens[at + 5].text == ")" && tokens[at + 6].text == "{" && !tokens[at + 2].text.starts_with("DISABLED_") &&
          !tokens[at + 4].text.starts_with("DISABLED_")
        ) {
          at += 6;
          depth = 1;
          returned = nullptr;
        }
        continue;
      }
      if (word == "{") {
        ++depth;
      } else if (word == "}") {
        --depth;
      } else if (depth == 1 && word == "return" && returned == nullptr) {
        returned = &tokens[at];
      } else if ((word == "KeepsRule" || word == "RefusedBy") && at + 2 < tokens.size() && tokens[at + 1].text == "(") {
        const auto name = tokens[at + 2].text;
        if (name.size() > 2 && name.starts_with('"') && name.ends_with('"')) {
          if (returned && earlyReturns && word == "RefusedBy") {
            earlyReturns->push_back(*returned);
            returned = nullptr;
          }
          tests.push_back({name.substr(1, name.size() - 2), tokens[at].line, word == "RefusedBy"});
        }
      }
    }
    return tests;
  }
} // namespace architecture_check
