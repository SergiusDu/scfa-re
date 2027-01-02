// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Runs a policy's types against the facts supplied for each scope.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "rule.h"

#include <array>
#include <map>
#include <type_traits>

namespace architecture_check
{
  struct ExceptionCount
  {
    std::size_t declared = 0;
    std::size_t suppressed = 0;
  };

  struct Evaluation
  {
    Faults faults;
    Faults excused; ///< what an exception has taken out of `faults`
    std::vector<std::string> told;
    std::size_t files = 0;
    std::map<std::string, ExceptionCount> exceptions;
  };

  template <class... Rules>
  struct RuleList
  {
    static void VisitRules(
      const auto& visit
    )
    {
      (visit(std::type_identity<Rules>{}), ...);
    }

    static constexpr std::array<std::string_view, sizeof...(Rules)> ids{Rules::id...};
    static_assert([] {
      for (std::size_t first = 0; first < ids.size(); ++first) {
        for (std::size_t second = first + 1; second < ids.size(); ++second) {
          if (ids[first] == ids[second]) {
            return false;
          }
        }
      }
      return true;
    }(), "Rule names in a policy must be unique");

    static void Judge(
      const auto& facts,
      Faults& faults
    )
    {
      (Run<Rules, false>(facts, faults), ...);
    }

    static void JudgeAfterExceptions(
      const auto& facts,
      Faults& faults
    )
    {
      (Run<Rules, true>(facts, faults), ...);
    }

    static void JudgeFiles(
      const auto& facts,
      Faults& faults
    )
    {
      ([&] {
        if constexpr (std::same_as<typename Rules::Facts::Scope, FileScope>) {
          Run<Rules, false>(facts, faults);
        }
      }(), ...);
    }

    static void JudgeFile(
      const auto& file,
      Faults& faults
    )
    {
      ([&] {
        if constexpr (std::same_as<typename Rules::Facts, std::remove_cvref_t<decltype(file)>>) {
          Rules::Judge(file, faults);
        }
      }(), ...);
    }

    static void JudgeTrees(
      const auto& facts,
      Faults& faults
    )
    {
      ([&] {
        if constexpr (std::same_as<typename Rules::Facts::Scope, TreeScope>) {
          Run<Rules, false>(facts, faults);
        }
      }(), ...);
    }

    static std::vector<SampleResult> CheckSamples(
      const auto& prepare
    )
    {
      std::vector<SampleResult> results;
      (Check<Rules>(prepare, results), ...);
      return results;
    }

  private:
    template <class Rule, bool AfterExceptions>
    static void Run(
      const auto& facts,
      Faults& faults
    )
    {
      if constexpr ((requires { typename Rule::AfterExceptions; }) == AfterExceptions) {
        const auto& input = facts(std::type_identity<typename Rule::Facts>{});
        if constexpr (std::same_as<typename Rule::Facts::Scope, FileScope>) {
          for (const auto& file : input) {
            Rule::Judge(file, faults);
          }
        } else {
          Rule::Judge(input, faults);
        }
      }
    }

    template <class Rule>
    static void Check(
      const auto& prepare,
      std::vector<SampleResult>& results
    )
    {
      Rule::CheckSamples([&](const auto& sample, SampleResult& result) {
        prepare(sample, [&](const typename Rule::Facts& facts) {
          ++result.evaluations;
          Rule::Judge(facts, result.found);
        });
      }, results);
    }
  };
} // namespace architecture_check
