// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// What the lists of exceptions allowed before a change and allow after it, and which code the change has brought.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code
#pragma once

#include "../core/rule.h"

#include <compare>
#include <map>
#include <optional>
#include <set>

namespace architecture_check
{
  /** One thing that a list allows. For a list without rules the list itself stands in the place of the rule. */
  struct ExceptionKey
  {
    std::string rule;
    std::string file;
    std::string use; ///< empty: the whole file

    auto operator<=>(const ExceptionKey&) const = default;
  };

  struct ExceptionAllowed
  {
    std::optional<long> most; ///< nothing: no count stands there
    std::string list;
    int line = 1;
  };

  using ExceptionAllowances = std::map<ExceptionKey, ExceptionAllowed>;

  /** Lines first to last, both of them in it. */
  struct LineRange
  {
    int first = 0;
    int last = 0;
  };

  /** The files as a change found them. A few hundred files at most; each list of ranges is sorted. */
  struct ChangedCode
  {
    std::map<std::string, std::string> movedFrom;   ///< by the new name; the old one is gone
    std::set<std::string> young;                    ///< files that were not there
    std::map<std::string, std::string> pathsBefore; ///< PathsBeforeMove: without their ending, by the new one
  };

  struct ExceptionHistory
  {
    using Scope = TreeScope;

    ExceptionAllowances before;
    ExceptionAllowances now;
    std::set<std::string> rulesBefore; ///< rules, and lists without rules, that were there before the change
    ChangedCode change;
    Faults excused; ///< Current allowances whose breach has no matching occurrence before the change.
  };
} // namespace architecture_check
