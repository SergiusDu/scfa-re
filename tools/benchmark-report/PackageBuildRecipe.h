// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#the-build-in-every-other-benchmark
#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace benchmark_report
{
  struct PackageBuildRecipe
  {
    std::string frozen;
    std::string baseline;
    std::string candidate;
    std::string packageDigest;
    std::string option;
  };

  inline constexpr std::string_view PackageBuildRecipeName = "build-recipe.fb";

  void WritePackageBuildRecipe(const std::filesystem::path& file, const PackageBuildRecipe& recipe);
  std::optional<PackageBuildRecipe> ReadPackageBuildRecipe(const std::filesystem::path& file);
} // namespace benchmark_report
