// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#the-build-in-every-other-benchmark
#pragma once

#include <span>
#include <string_view>

namespace benchmark_report
{
  int SealPackageBuildRecipe(std::span<const std::string_view> arguments);
  int RebuildPackagedBuilds(std::span<const std::string_view> arguments, std::string_view reporter);
} // namespace benchmark_report
