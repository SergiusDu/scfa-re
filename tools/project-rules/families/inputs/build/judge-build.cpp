// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Runs the configured build, workflow and document rules on one snapshot.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "judge-build.h"
#include "../registry.h"
#include "../game-modules/judge-game-modules.h"
#include "../includes/judge-include-capitals.h"
#include "../names/read-naming-settings.h"

#include <algorithm>

namespace architecture_check
{
  Faults JudgeFiles(
    const Tree& tree
  )
  {
    const BuildInput input(tree);
    const auto rows = ReadRows(input);
    const auto checks = ReadChecks(tree.texts);
    const auto bare = ReadBareMarks(rows);
    const auto files = ReadBuildFiles(input, rows, bare);
    Faults faults;
    BuildRules::JudgeFiles([&]<class Facts>(std::type_identity<Facts>) -> const auto& {
      if constexpr (std::same_as<Facts, CppFile>) {
        return checks;
      } else {
        static_assert(std::same_as<Facts, BuildFileFacts>);
        return files;
      }
    }, faults);
    return faults;
  }

  Verdict JudgeUsing(
    const Tree& tree,
    const std::string& today,
    const FamilyInputs& stored
  )
  {
    BuildInput input(tree, stored.commands);
    if (stored.begin) {
      stored.begin();
    }
    Rows rows = ReadRows(input);
    Verdict verdict;
    verdict.files = static_cast<std::size_t>(std::ranges::count_if(tree.names, IsBuildFile));
    // A check that saw nothing has checked nothing.
    if (rows.rules.empty() || rows.layers.empty() || rows.marks.empty() || verdict.files < rows.entries.size()) {
      verdict.faults.push_back(
        {"file-owner",
         kRules,
         1,
         "nothing",
         "no rows or no files were given, so nothing was looked at",
         "Start it with `scfa test dev scripts` in a checkout"}
      );
      if (stored.keepCommands) {
        stored.keepCommands(input.commands);
      }
      return verdict;
    }
    const LayerGraph graph = ReadLayerGraph(input, rows, tree.readReferenced);
    const auto checks = ReadChecks(tree.texts, stored.checks);
    const LayerFacts layers = ReadLayerFacts(input, graph, checks, tree.readReferenced);
    const auto bare = ReadBareMarks(rows);
    const auto files = ReadBuildFiles(input, rows, bare);
    const auto contexts = ReadFileContexts(input, rows, files, graph.commands);
    const auto& sampleCounts = RuleSampleCounts();
    const BuildTreeFacts build{input, rows, RuleIds(), checks, &sampleCounts};
    ExceptionReview review;
    const auto facts = [&]<class Facts>(std::type_identity<Facts>) -> const auto& {
      if constexpr (std::same_as<Facts, CppFile>) {
        return checks;
      } else if constexpr (std::same_as<Facts, LayerFacts>) {
        return layers;
      } else if constexpr (std::same_as<Facts, LayerGraph>) {
        return graph;
      } else if constexpr (std::same_as<Facts, BuildTreeFacts>) {
        return build;
      } else if constexpr (std::same_as<Facts, BuildFileFacts>) {
        return files;
      } else if constexpr (std::same_as<Facts, BuildFileContexts>) {
        return contexts;
      } else {
        static_assert(std::same_as<Facts, ExceptionReview>);
        return review;
      }
    };
    const auto judgeFile =
      [&]<class Policy>(
        std::type_identity<Policy>, const auto& file, std::string_view name, FileFacts type, Faults& faults
      ) {
      const auto judge = [&](Faults& found) {
        Policy::JudgeFile(file, found);
      };
      if (stored.judge) {
        stored.judge(name, type, judge, faults);
      } else {
        judge(faults);
      }
    };
    for (const auto& file : files) {
      judgeFile(std::type_identity<BuildRules>{}, file, file.name, FileFacts::Build, verdict.faults);
    }
    for (const auto& file : checks) {
      judgeFile(std::type_identity<BuildRules>{}, file, file.path, FileFacts::Cpp, verdict.faults);
    }
    BuildRules::JudgeTrees(facts, verdict.faults);
    JudgeWorkflows(tree.texts, tree.names, input.commands, [&](const auto& file, auto& faults) {
      judgeFile(std::type_identity<WorkflowRules>{}, file, file.path, FileFacts::Workflow, faults);
    }, verdict.faults, stored.workflows);
    JudgeDocuments(input, [&](const auto& file, auto& faults) {
      judgeFile(std::type_identity<DocumentRules>{}, file, file.markdown.path, FileFacts::Document, faults);
    }, verdict.faults, stored.documents);
    if (rows.rules.contains(std::string(DuplicateNames::id))) {
      const auto settings = input.commands.find(kNamingSettings);
      JudgeSpecificNames(
        tree.names, settings == input.commands.end() ? std::span<const Command>{} : settings->second, verdict.faults
      );
    }
    if (rows.rules.contains(std::string(IncludeCapitals::id))) {
      const auto outside = input.commands.find(kCapitalHeaders);
      JudgeIncludeCapitals(
        tree, outside == input.commands.end() ? std::span<const Command>{} : outside->second, verdict.faults
      );
    }
    if (std::ranges::any_of(GameModuleRules::ids, [&](const auto rule) {
      return rows.rules.contains(std::string(rule));
    })) {
      JudgeGameModules(tree, input.commands, verdict);
    }
    review.faults = ReviewBuildExceptions(rows, today, verdict);
    BuildRules::JudgeAfterExceptions(facts, verdict.faults);
    verdict.targetOwners = TargetOwners(graph);
    verdict.exceptionRows = rows.exceptions.size();
    verdict.rules = std::move(rows.rules);
    if (stored.keepCommands) {
      stored.keepCommands(input.commands);
    }
    return verdict;
  }

  Verdict Judge(
    const Tree& tree,
    const std::string& today
  )
  {
    return JudgeUsing(tree, today, {});
  }
} // namespace architecture_check
