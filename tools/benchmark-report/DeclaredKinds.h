// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#declared-differences
#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace benchmark_report
{
  enum class BuildDifferenceKind : std::uint8_t
  {
    Sources,
    Compiler,
    Linker,
    CxxLibrary,
    CRuntime,
    Sdk,
    Dependencies,
    BuildTools,
    BuildFiles,
    Settings,
    Profile,
    Toolchain
  };

  struct BuildDifferenceLabel
  {
    BuildDifferenceKind kind;
    std::string scope;
    bool operator==(const BuildDifferenceLabel&) const = default;
  };

  enum class BuildDifferenceEvidence : std::uint8_t
  {
    Observed,
    DeclaredInput,
    PendingRead,
    LeftOut
  };

  struct BuildInputDifference
  {
    std::string subject;
    std::vector<BuildDifferenceLabel> labels;
    BuildDifferenceEvidence evidence;
  };

  struct BuildDifferenceQuestion
  {
    enum class InputScope : std::uint8_t
    {
      BuildRecipes,
      SharedRecipeSources
    };

    std::vector<BuildDifferenceLabel> selectors;
    std::string settingOverride;
    InputScope inputScope = InputScope::BuildRecipes;
  };

  struct BuildDifferenceJudgment
  {
    std::vector<std::string> refusals;
    std::vector<BuildDifferenceLabel> pending;
    std::string attribution;
    std::vector<BuildDifferenceLabel> declared;
  };

  std::string_view BuildDifferenceKindName(BuildDifferenceKind kind);
  std::string DescribeBuildDifferenceLabels(std::span<const BuildDifferenceLabel> labels);
  BuildDifferenceQuestion ParseBuildDifferenceQuestion(std::span<const std::string_view> words);
  BuildDifferenceJudgment JudgeBuildDifferences(
    const BuildDifferenceQuestion& question,
    std::span<const BuildInputDifference> differences,
    bool complete
  );
} // namespace benchmark_report
