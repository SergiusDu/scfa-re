// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The facts that build rules ask of an inventory in memory.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../../facts/check-inventory.h"
#include "build-input.h"
#include "../../facts/cpp.h"
#include "layers.h"

namespace architecture_check
{
  Rows ReadRows(const BuildInput& input);
  Rows ReadRows(const Texts& texts);
  std::vector<SampleResult> CheckBuildSamples();
  LayerGraph ReadLayerGraph(const BuildInput& tree, const Rows& rows, const ReferenceReader& read = {});
  BareMarks ReadBareMarks(const Rows& rows);
  std::vector<BuildFileFacts> ReadBuildFiles(const BuildInput& tree, const Rows& rows, const BareMarks& bare);
  BuildFileContexts ReadFileContexts(
    const BuildInput& tree,
    const Rows& rows,
    std::span<const BuildFileFacts> files,
    std::span<const Command> expanded
  );
  using CheckReader = std::function<CppFile(const std::string&, const std::string&)>;
  CppFile ReadCheck(const std::string& file, const std::string& text);
  std::vector<CppFile> ReadChecks(const Texts& texts, const CheckReader& read = {});
  void ReadCMakeUses(
    const BuildInput& tree,
    const LayerGraph& graph,
    std::vector<CMakeUse>& uses,
    const ReferenceReader& read
  );
  LayerFacts ReadLayerFacts(
    const BuildInput& tree,
    const LayerGraph& graph,
    std::span<const CppFile> checks,
    const ReferenceReader& read = {}
  );
  std::set<std::string> TargetOwners(const LayerGraph& graph);
} // namespace architecture_check
