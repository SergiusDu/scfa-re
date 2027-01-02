// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// A family contributes its rule IDs, executed samples and coverage.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../selectors.h"
#include "documents/judge-documents.h"
#include "workflows/judge-workflows.h"
#include "../build/exception-for-new-code.h"
#include "../build/rule-page-reductions.h"
#include "../build/generated-edges.h"
#include "../documents/document-policy.h"
#include "../../facts/rule-page.h"
#include "../build/build-policy.h"

namespace architecture_check
{
  struct RuleFamily
  {
    std::span<const std::string_view> ids;
    std::vector<SampleResult> (*samples)();
    void (*describe)(RulePage& page, const Texts& texts);
  };

  RuleFamily RegisterBuild();
  RuleFamily RegisterDocuments();
  RuleFamily RegisterWorkflows();
  RuleFamily RegisterSpecificNames();
  RuleFamily RegisterIncludes();
  RuleFamily RegisterGameModules();
  std::span<const RuleFamily> RegisteredFamilies();

  std::span<const std::string_view> RuleIds();
  std::vector<SampleResult> CheckRuleSamples();
  const std::map<std::string_view, SampleCounts>& RuleSampleCounts();

  template <class Facts>
  constexpr const char* Domain()
  {
    if constexpr (std::same_as<Facts, CppFile>) {
      return "C++ checks";
    } else if constexpr (std::same_as<Facts, BuildFileFacts> || std::same_as<Facts, BuildFileContexts>) {
      return "build files";
    } else if constexpr (std::same_as<Facts, LayerGraph>) {
      return "build commands";
    } else if constexpr (std::same_as<Facts, LayerFacts> || std::same_as<Facts, BuildTreeFacts>) {
      return "build and check texts";
    } else if constexpr (std::same_as<Facts, ExceptionReview>) {
      return "exception rows";
    } else if constexpr (std::same_as<Facts, WorkflowFile>) {
      return "workflow files";
    } else if constexpr (std::same_as<Facts, WorkflowTree>) {
      return "workflow tree";
    } else if constexpr (std::same_as<Facts, GuideFile>) {
      return "Markdown guides";
    } else if constexpr (std::same_as<Facts, DocumentTree>) {
      return "document tree";
    } else if constexpr (std::same_as<Facts, TargetReply>) {
      return "generated targets";
    } else if constexpr (std::same_as<Facts, ExceptionHistory>) {
      return "lists of exceptions";
    } else {
      static_assert(std::same_as<Facts, RuleReview>);
      return "rule pages";
    }
  }

  template <class Policy>
  void Describe(
    RulePage& page
  )
  {
    Policy::VisitRules([&]<class Rule>(std::type_identity<Rule>) {
      auto& entry = page.rules.at(std::string(Rule::id));
      using Facts = typename Rule::Facts;
      entry.scopes.insert(
        {std::same_as<typename Facts::Scope, FileScope> ? "file" : "tree", DescribeInput(Domain<Facts>())}
      );
    });
  }

} // namespace architecture_check
