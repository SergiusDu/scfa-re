// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Identifies the files that keep the exception comparison and the refusal text in effect.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code
#pragma once

#include "text-rules.h"
#include "../../core/ban-on-going-round.h"

namespace architecture_check
{
  /**
   * The other half of exception-for-new-code, on the files alone: the ban stands in every refusal, and the comparison
   * of the exceptions is asked wherever the rules are.
   */
  struct NoWayRound
  {
    using Facts = BuildTreeFacts;
    static constexpr std::string_view id = "exception-for-new-code";
    static constexpr std::string_view scope = "what prints a refusal, and what asks the rules";
    static constexpr auto fault = "cmake/base/marks/fault.cmake";
    static constexpr auto asks = "cmake/launch/rules.cmake";
    static constexpr auto tests = "tests/launch/Rules.h";
    static constexpr auto build = "tools/project-rules/adapters/judge-source-tree.cpp";
    static constexpr auto page = "tools/project-rules/adapters/write-rule-page.cpp";
    static constexpr auto exceptions = "tools/project-rules/adapters/compare-exceptions-with-before.cpp";
    static constexpr std::array guardedFiles{fault, asks, tests, build, page, exceptions};
    static constexpr auto call =
      "function(scfa_ask_rules)\n  scfa_refuse_exceptions_for_new_code(a b c)\nendfunction()\n"
      "function(scfa_judge_files)\n  scfa_ask_rules(a b c)\nendfunction()";
    static constexpr TreeSample guardedCheckout{
      {{{asks, call},
        {fault, kNoWayRound},
        {tests, "std::string(kNoWayRound)"},
        {build, "std::string(kNoWayRound)"},
        {page, "std::string(kNoWayRound)"},
        {exceptions, "std::string(kNoWayRound)"}}}
    };
    static constexpr std::array breaches{
      PlantedBreach<TreeSample>{
        guardedCheckout.With(fault, {fault, "message(FATAL_ERROR \"cure it\")"}),
        {fault, 1, "without the ban"}
      },
      PlantedBreach<TreeSample>{guardedCheckout.With(tests, {tests, "breach.todo;"}), {tests, 1, "without the ban"}},
      PlantedBreach<TreeSample>{guardedCheckout.With(asks, {}), {asks, 1, "missing or renamed"}},
      PlantedBreach<TreeSample>{
        guardedCheckout.With(page, {"tools/project-rules/adapters/moved-rule-page.cpp", "std::string(kNoWayRound)"}),
        {page, 1, "missing or renamed"}
      },
      PlantedBreach<TreeSample>{
        guardedCheckout
          .With(
            asks,
            {asks,
             "function(scfa_ask_rules)\nendfunction()\nfunction(scfa_judge_files)\n  scfa_ask_rules(a b "
             "c)\nendfunction()"}
          ),
        {asks, 1, "scfa_ask_rules no longer calls scfa_refuse_exceptions_for_new_code"}
      },
      PlantedBreach<TreeSample>{
        guardedCheckout.With(
          asks,
          {asks,
           "function(scfa_ask_rules)\n  if(NOT SCFA_QUICK)\n    scfa_refuse_exceptions_for_new_code(a b c)\n  "
           "endif()\nendfunction()\nfunction(scfa_judge_files)\n  scfa_ask_rules(a b c)\nendfunction()"}
        ),
        {asks, 1, "only under a condition"}
      },
      PlantedBreach<TreeSample>{
        guardedCheckout.With(
          asks,
          {asks,
           "function(scfa_ask_rules)\n  scfa_refuse_exceptions_for_new_code(a b "
           "c)\nendfunction()\nfunction(scfa_judge_files)\nendfunction()"}
        ),
        {asks, 1, "scfa_judge_files no longer calls scfa_ask_rules"}
      }
    };
    static constexpr std::array clean{guardedCheckout};
    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
