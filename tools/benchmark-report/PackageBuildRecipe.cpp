// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#the-build-in-every-other-benchmark
#include "PackageBuildRecipe.h"

#include "BuildRecordIO.h"
#include "files-read-record_generated.h"

namespace benchmark_report
{
  namespace
  {
    constexpr char PackageBuildRecipeIdentifier[] = "SBP1";

    bool Hexadecimal(
      const std::string_view text
    )
    {
      return text.find_first_not_of("0123456789abcdef") == text.npos;
    }

    bool ValidPackageBuildRecipe(
      const PackageBuildRecipe& recipe
    )
    {
      const auto digits = recipe.frozen.size();
      return (digits == 40 || digits == 64) && recipe.baseline.size() == digits && recipe.candidate.size() == digits &&
        Hexadecimal(recipe.frozen) && Hexadecimal(recipe.baseline) && Hexadecimal(recipe.candidate) &&
        recipe.packageDigest.size() == 64 && Hexadecimal(recipe.packageDigest) &&
        recipe.option.find('\0') == std::string::npos;
    }
  } // namespace

  void WritePackageBuildRecipe(
    const std::filesystem::path& file,
    const PackageBuildRecipe& recipe
  )
  {
    if (!ValidPackageBuildRecipe(recipe)) {
      throw std::runtime_error("invalid package build recipe fields");
    }
    flatbuffers::FlatBufferBuilder buffer;
    const auto row = record::CreatePackageBuildRecipe(
      buffer,
      buffer.CreateString(recipe.frozen),
      buffer.CreateString(recipe.baseline),
      buffer.CreateString(recipe.candidate),
      buffer.CreateString(recipe.packageDigest),
      buffer.CreateString(recipe.option)
    );
    buffer.FinishSizePrefixed(row, PackageBuildRecipeIdentifier);
    PublishBuildRecord(file, buffer);
  }

  std::optional<PackageBuildRecipe> ReadPackageBuildRecipe(
    const std::filesystem::path& file
  )
  {
    std::error_code error;
    if (!std::filesystem::is_regular_file(std::filesystem::symlink_status(file, error))) {
      return std::nullopt;
    }
    std::ifstream input(file, std::ios::binary);
    const auto bytes = ReadVerifiedBuildRecord<record::PackageBuildRecipe>(input, PackageBuildRecipeIdentifier);
    if (bytes.empty()) {
      return std::nullopt;
    }
    const auto& row = *flatbuffers::GetSizePrefixedRoot<record::PackageBuildRecipe>(bytes.data());
    PackageBuildRecipe recipe{
      row.frozen()->str(), row.baseline()->str(), row.candidate()->str(), row.package_digest()->str(), row.option()->str()
    };
    if (!ValidPackageBuildRecipe(recipe)) {
      return std::nullopt;
    }
    return recipe;
  }
} // namespace benchmark_report
