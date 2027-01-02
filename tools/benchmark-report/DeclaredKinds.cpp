// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#declared-differences
#include "DeclaredKinds.h"

#include <algorithm>
#include <array>
#include <format>
#include <optional>
#include <stdexcept>

namespace benchmark_report
{
  namespace
  {
    using enum BuildDifferenceKind;
    constexpr std::array KindNames{
      "sources",
      "compiler",
      "linker",
      "cxx-library",
      "c-runtime",
      "sdk",
      "dependencies",
      "build-tools",
      "build-files",
      "settings",
      "profile",
      "toolchain"
    };
    constexpr std::array ToolchainMembers{Compiler, Linker, CxxLibrary, CRuntime, Sdk};

    std::string DescribeLabel(
      const BuildDifferenceLabel& label
    )
    {
      return label.scope.empty() ? std::string(BuildDifferenceKindName(label.kind))
                                 : std::format("{}:{}", BuildDifferenceKindName(label.kind), label.scope);
    }

    bool Matches(
      const BuildDifferenceLabel& selector,
      const BuildDifferenceLabel& label
    )
    {
      if (selector.kind == label.kind) {
        return selector.scope.empty() || selector.scope == label.scope;
      }
      if (selector.kind == Toolchain) {
        return std::ranges::contains(ToolchainMembers, label.kind);
      }
      return false;
    }

    BuildDifferenceLabel ParseSelector(
      std::string_view word
    )
    {
      const auto colon = word.find(':');
      const auto name = word.substr(0, colon);
      const auto position = std::ranges::find(KindNames, name);
      if (position == KindNames.end()) {
        throw std::runtime_error(std::format("unknown comparison kind {}", name));
      }
      const auto kind = static_cast<BuildDifferenceKind>(position - KindNames.begin());
      std::string_view scope;
      if (colon != word.npos) {
        scope = word.substr(colon + 1);
        if (
          (kind != Dependencies && kind != Settings) || scope.empty() ||
          scope.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_.") != scope.npos
        ) {
          throw std::runtime_error(std::format("invalid scoped comparison kind {}", word));
        }
      }
      return {kind, std::string(scope)};
    }
  } // namespace

  std::string_view BuildDifferenceKindName(
    const BuildDifferenceKind kind
  )
  {
    return KindNames.at(static_cast<std::size_t>(kind));
  }

  std::string DescribeBuildDifferenceLabels(
    const std::span<const BuildDifferenceLabel> labels
  )
  {
    std::string text;
    for (const auto& label : labels) {
      if (!text.empty()) {
        text += ", ";
      }
      text += DescribeLabel(label);
      if (label.kind == Toolchain) {
        text += " (compiler, linker, cxx-library, c-runtime, sdk)";
      }
    }
    return text;
  }

  BuildDifferenceQuestion ParseBuildDifferenceQuestion(
    std::span<const std::string_view> words
  )
  {
    BuildDifferenceQuestion question;
    if (!words.empty() && words.front() == "--shared-recipe") {
      question.inputScope = BuildDifferenceQuestion::InputScope::SharedRecipeSources;
      words = words.subspan(1);
    }
    if (words.empty()) {
      question.selectors.push_back({Sources, {}});
    } else if (words.size() == 1 && words.front() == "--same") {
      return question;
    } else if (words.size() > 1 && words.front() == "--option") {
      for (const auto option : words.subspan(1)) {
        const auto row = option.substr(0, option.find('='));
        question.selectors.push_back(ParseSelector(std::format("settings:{}", row)));
        if (!question.settingOverride.empty()) {
          question.settingOverride += ' ';
        }
        question.settingOverride += option;
      }
    } else if (words.size() > 1 && words.front() == "--differs") {
      for (const auto word : words.subspan(1)) {
        auto selector = ParseSelector(word);
        if (std::ranges::any_of(question.selectors, [&](const auto& existing) {
          return existing.kind == selector.kind && existing.scope == selector.scope;
        })) {
          throw std::runtime_error(std::format("comparison kind {} was named twice", word));
        }
        question.selectors.push_back(std::move(selector));
      }
    } else {
      throw std::runtime_error("use --same, --option <row>, or --differs <kind>...");
    }
    return question;
  }

  BuildDifferenceJudgment JudgeBuildDifferences(
    const BuildDifferenceQuestion& question,
    const std::span<const BuildInputDifference> differences,
    const bool complete
  )
  {
    BuildDifferenceJudgment judgment;
    judgment.declared = question.selectors;
    std::vector<bool> found(question.selectors.size());
    std::optional<BuildDifferenceKind> soleKind;
    bool mixed = false;
    std::vector<bool> pending(question.selectors.size());
    for (const auto& difference : differences) {
      if (difference.evidence == BuildDifferenceEvidence::LeftOut) {
        continue;
      }
      if (difference.evidence == BuildDifferenceEvidence::PendingRead) {
        if (!complete) {
          for (std::size_t i = 0; i < pending.size(); ++i) {
            pending[i] = pending[i] || std::ranges::any_of(difference.labels, [&](const auto& label) {
              return Matches(question.selectors[i], label);
            });
          }
          continue;
        }
      }
      if (difference.labels.empty()) {
        judgment.refusals.push_back(std::format("{} has no comparison label", difference.subject));
        continue;
      }
      bool admitted = false;
      for (std::size_t i = 0; i < question.selectors.size(); ++i) {
        if (std::ranges::any_of(difference.labels, [&](const auto& label) {
          return Matches(question.selectors[i], label);
        })) {
          admitted = true;
          if (!complete || difference.evidence == BuildDifferenceEvidence::Observed) {
            found[i] = true;
          }
        }
      }
      if (complete && difference.evidence != BuildDifferenceEvidence::Observed) {
        judgment.refusals.push_back(std::format("{} has no observed evidence", difference.subject));
      }
      if (!admitted) {
        judgment.refusals.push_back(
          std::format("{} [{}] was not declared", difference.subject, DescribeBuildDifferenceLabels(difference.labels))
        );
      }
      const auto kind = difference.labels.front().kind;
      mixed |= difference.labels.size() != 1 || (soleKind && *soleKind != kind);
      soleKind = kind;
    }
    for (std::size_t i = 0; i < found.size(); ++i) {
      if (!found[i]) {
        if (pending[i]) {
          judgment.pending.push_back(question.selectors[i]);
        } else {
          judgment.refusals.push_back(std::format("{} has no difference", DescribeLabel(question.selectors[i])));
        }
      }
    }
    if (complete && judgment.refusals.empty()) {
      if (mixed) {
        judgment.attribution = "Both builds as a whole";
      } else if (soleKind) {
        judgment.attribution = std::format("{} alone", BuildDifferenceKindName(*soleKind));
      } else {
        judgment.attribution = "Control";
      }
    }
    return judgment;
  }
} // namespace benchmark_report
