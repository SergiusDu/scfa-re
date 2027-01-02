// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Registers the rules of the build and makes the facts of their planted breaches.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#rule-coverage
#include "../registry.h"
#include "../../build/facts.h"
#include "../../selectors.h"
#include "../../build/build-policy.h"
#include "../../build/exception-for-new-code.h"
#include "../../build/rule-page-reductions.h"
#include "../../build/generated-edges.h"
#include "../../build/dispatch.h"
#include "../../../readers/read-build-text.h"

#include <algorithm>

namespace architecture_check
{
  namespace
  {
    void Prepare(
      const CppSample& sample,
      const auto& visit
    )
    {
      if (IsCheck(std::string(sample.file))) {
        visit(ReadCpp(sample.file, sample.text));
      }
    }

    void Prepare(
      const LayerSample& sample,
      const auto& visit
    )
    {
      Tree tree;
      tree.names.emplace(sample.file);
      if (!sample.target.empty()) {
        tree.names.emplace(sample.target);
      }
      tree.texts.emplace(sample.file, sample.text);
      if (!sample.targetText.empty()) {
        tree.texts.emplace(sample.target, sample.targetText);
      }
      Rows rows;
      rows.layers = {"settings", "base", "launch"};
      rows.entries.emplace("tests/launch/", Entry{"launch", "script", 1});
      rows.entries.emplace(kPresets, Entry{"launch", "entry", 1});
      const BuildInput input(tree);
      const LayerGraph graph = ReadLayerGraph(input, rows);
      visit(ReadLayerFacts(input, graph, ReadChecks(tree.texts)));
    }

    void Prepare(
      const EdgeSample& sample,
      const auto& visit
    )
    {
      Tree tree;
      tree.texts.emplace(sample.file, sample.text);
      if (!sample.other.empty()) {
        tree.texts.emplace(sample.other, sample.definition);
      }
      Rows rows;
      rows.layers = {"settings", "base", "launch"};
      if (sample.dispatchRow) {
        rows.dispatch[std::string(sample.file)] = {{"message"}, {}};
      }
      visit(ReadLayerGraph(BuildInput(tree), rows));
    }

    void Prepare(
      const FileSample& sample,
      const auto& visit
    )
    {
      Tree tree;
      tree.texts.emplace(sample.file, sample.text);
      tree.names.emplace(sample.file);
      Rows rows;
      rows.marks.emplace(
        "scfa_run", Marks{{"WHY", "COMMAND"}, {}, {"COMMAND"}, {"execute_process"}, "cmake/base/run/"}
      );
      const BuildInput input(tree);
      const auto bare = ReadBareMarks(rows);
      const auto files = ReadBuildFiles(input, rows, bare);
      if constexpr (requires { visit(ReadFileContexts(input, rows, files, {})); }) {
        const auto graph = ReadLayerGraph(input, rows);
        visit(ReadFileContexts(input, rows, files, graph.commands));
      } else {
        for (const auto& file : files) {
          visit(file);
        }
      }
    }

    void Prepare(
      const TreeSample& sample,
      const auto& visit
    )
    {
      Tree tree;
      for (const auto& file : sample.files) {
        if (!file.file.empty()) {
          tree.names.emplace(file.file);
          tree.texts.emplace(file.file, file.text);
        }
      }
      const BuildInput input(tree);
      const auto rows = ReadRows(input);
      const auto checks = ReadChecks(tree.texts);
      visit(BuildTreeFacts{input, rows, {}, checks});
    }

    void Prepare(
      const ExceptionSample& sample,
      const auto& visit
    )
    {
      const Texts texts{
        {kRules, "scfa_rule(layer-upwards HOME text PAGE CHECKS.md REASON \"layers have one direction\")"},
        {kExceptions, std::string(sample.row)}
      };
      Evaluation result;
      visit(ExceptionReview{ReviewBuildExceptions(ReadRows(texts), "2026-12-26", result)});
    }
  } // namespace

  std::vector<SampleResult> CheckBuildSamples()
  {
    auto samples = BuildRules::CheckSamples([](const auto& sample, const auto& visit) {
      Prepare(sample, visit);
    });
    samples.append_range(TargetReplyRules::CheckSamples([](const auto& sample, const auto& visit) {
      visit(sample.Graph());
    }));
    samples.append_range(RulePageRules::CheckSamples([](const auto& sample, const auto& visit) {
      sample.Check(visit);
    }));
    samples.append_range(ExceptionHistoryRules::CheckSamples([](const auto& sample, const auto& visit) {
      sample.Check(visit);
    }));
    return samples;
  }

  RuleFamily RegisterBuild()
  {
    static constexpr auto ids = [] {
      std::array<std::string_view, BuildRules::ids.size() + RulePageRules::ids.size()>
        all; // that of ExceptionHistoryRules stands in the first
      const auto tail = std::ranges::copy(BuildRules::ids, all.begin()).out;
      std::ranges::copy(RulePageRules::ids, tail);
      return all;
    }();
    return {ids, CheckBuildSamples, [](RulePage& page, const Texts&) {
      Describe<BuildRules>(page);
      Describe<TargetReplyRules>(page);
      Describe<RulePageRules>(page);
      Describe<ExceptionHistoryRules>(page);
    }};
  }
} // namespace architecture_check
