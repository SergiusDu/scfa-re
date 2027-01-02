// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The two kinds of rule and the cases each must carry.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include <concepts>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace architecture_check
{
  struct FileScope
  {};
  struct TreeScope
  {};

  struct Fault
  {
    std::string rule;
    std::string file;
    int line = 1;
    std::string key; ///< What an exception names after USES.
    std::string found;
    std::string next;
    std::string subject{}; ///< Stable exception identity when the finding can point to several files.
    std::string operand{}; ///< Semantic operand for distinguishing occurrences of the same allowance.

    bool operator==(const Fault&) const = default;
  };
  using Faults = std::vector<Fault>;

  struct ExpectedFault
  {
    std::string_view file;
    int line;
    std::string_view words;
  };

  template <class Input>
  struct PlantedBreach
  {
    Input input;
    ExpectedFault expected;
    std::span<const ExpectedFault> additional{};
  };

  struct SampleResult
  {
    std::string_view rule;
    Faults found;
    std::vector<ExpectedFault> expected;
    std::size_t evaluations = 0;
  };

  bool SamplePassed(const SampleResult& sample);

  struct SampleCounts
  {
    std::size_t refused = 0;
    std::size_t clean = 0;
    std::size_t failed = 0;
    std::string firstFailure{}; ///< what the first failed sample expected, and what the rule found
  };

  template <class Definition>
  struct RuleWithSamples : Definition
  {
    static_assert(requires { requires !Definition::breaches.empty(); }, "A rule requires a planted breach");
    static_assert(requires { requires !Definition::clean.empty(); }, "A rule requires a clean sample");

    template <class Prepare>
    static void CheckSamples(
      const Prepare& prepare,
      std::vector<SampleResult>& results
    )
    {
      for (const auto& breach : Definition::breaches) {
        SampleResult result{Definition::id, {}, {breach.expected}};
        result.expected.append_range(breach.additional);
        prepare(breach.input, result);
        results.push_back(std::move(result));
      }
      for (const auto& clean : Definition::clean) {
        SampleResult result{Definition::id, {}, {}};
        prepare(clean, result);
        results.push_back(std::move(result));
      }
    }
  };

  template <class Definition>
  struct FileRule : RuleWithSamples<Definition>
  {
    using Facts = typename Definition::Facts;
    static_assert(std::same_as<typename Facts::Scope, FileScope>, "A file rule requires facts of one file");

    static void Judge(
      const Facts& file,
      Faults& faults
    )
    {
      Definition::Judge(file, faults);
    }
  };

  template <class Definition>
  struct TreeRule : RuleWithSamples<Definition>
  {
    using Facts = typename Definition::Facts;
    static_assert(std::same_as<typename Facts::Scope, TreeScope>, "A tree rule requires facts of the whole tree");

    static void Judge(
      const Facts& tree,
      Faults& faults
    )
    {
      Definition::Judge(tree, faults);
    }
  };
} // namespace architecture_check
