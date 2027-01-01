// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#all-differences-not-the-known-ones
#pragma once

#include "DeclaredKinds.h"

namespace benchmark_report
{
  enum class BuildArgumentOrigin : std::uint8_t
  {
    Recipe,
    Driver
  };

  std::vector<BuildInputDifference> CompareConfiguredActionWords(
    std::string_view action,
    std::string_view rule,
    std::span<const std::string> baseline,
    std::span<const std::string> candidate,
    BuildArgumentOrigin origin = BuildArgumentOrigin::Recipe
  );

  /// What a compile that only one side has belongs to: `source` as the plan names it, `known` whether the other side
  /// compiles that file too, for another target. No label: nobody has judged such a place.
  std::vector<BuildDifferenceLabel> LoneCompileKind(std::string_view source, bool known);
} // namespace benchmark_report
