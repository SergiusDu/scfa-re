// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#declared-differences
#pragma once

#include "DeclaredKinds.h"

#include <array>
#include <filesystem>

namespace benchmark_report
{
  struct FrozenBuildPreflight
  {
    std::array<std::string, 2> sourceTrees;
    std::vector<BuildInputDifference> differences;
    BuildDifferenceJudgment judgment;
  };

  /** Reads two resolved commits from the same object store. Only the caller's scratch directory receives writes. */
  FrozenBuildPreflight CompareFrozenBuildInputs(
    const std::filesystem::path& gitProgram,
    const std::filesystem::path& repository,
    const std::filesystem::path& scratch,
    const std::array<std::string_view, 2>& commits,
    const BuildDifferenceQuestion& question
  );

  int RunFrozenBuildPreflight(std::span<const std::string_view> arguments);
} // namespace benchmark_report
