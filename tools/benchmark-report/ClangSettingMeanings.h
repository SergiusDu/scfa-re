// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#declared-differences
#pragma once

#include "DeclaredKinds.h"

namespace benchmark_report
{
  /** Compares one action's effective settings. Each input contains the setting words of a Clang driver answer. */
  std::vector<BuildInputDifference> CompareClangSettingMeanings(
    std::string_view action,
    std::span<const std::string> baseline,
    std::span<const std::string> candidate
  );

  std::vector<std::string> ClangSettingWords(std::span<const std::string> driverAnswer);
} // namespace benchmark_report
