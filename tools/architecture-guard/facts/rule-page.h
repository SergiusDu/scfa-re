// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Records the scope, inputs, plants and exceptions of each rule.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../core/rule.h"

#include <compare>
#include <map>
#include <set>

namespace architecture_check
{
  struct RuleCoverage
  {
    std::string kind;
    std::string input;

    auto operator<=>(const RuleCoverage&) const = default;
  };

  struct RuleEntry
  {
    std::set<RuleCoverage> scopes;
    std::size_t plants = 0;
    std::size_t exceptions = 0;
    std::size_t clean = 0;
  };

  struct RulePage
  {
    std::map<std::string, RuleEntry> rules;
  };

  struct RuleChange
  {
    std::string rule;
    std::string kind;
    std::string detail;

    auto operator<=>(const RuleChange&) const = default;
  };

  struct RuleReview
  {
    using Scope = TreeScope;

    const RulePage& base;
    const RulePage& now;
    const std::map<RuleChange, std::string>& reasons;
  };
} // namespace architecture_check
