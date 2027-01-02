// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#machine-read-evidence
#pragma once

#include "BuildWorkspace.h"

namespace benchmark_report
{
  BuildReadEvidence CollectBuildReads(
    const BuildStudyPaths& paths,
    const BuildPlan& plan,
    std::span<const NinjaDependencyRecord> dependencies,
    std::span<const std::string> environment
  );
} // namespace benchmark_report
