// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#the-build-as-the-work
#pragma once

#include "BuildEvidence.h"
#include "BuildProcess.h"
#include "BuildReadEvidence.h"

namespace benchmark_report
{
  struct BuildStudyPaths
  {
    std::filesystem::path root, active, source, binary;
    std::string cmake, recipe, form, jobs, host;
    std::string packageTarget, packageConfigurePreset;
    bool recordBuildReads = false;
    bool keepConfigureSnapshot = false;
    std::filesystem::path nativeLinkRecorder{};
  };

  struct FrozenBuild
  {
    std::filesystem::path input, saved;
    std::string name, option;
    BuildPlan plan, uncached;
    std::filesystem::path packageDigests;
    std::string revisionToMaterialize;
    std::filesystem::path revisionRepository;
    std::uintmax_t observationReserve = 0;
    BuildReadEvidence reads{};
    BuildReadEvidence uncachedReads{};
  };

  std::string ReadBuildLog(const std::filesystem::path& file);
  std::string NinjaLog(const std::filesystem::path& binary);
  std::string ReadConfigureCache(const std::filesystem::path& binary);
  std::string ConfigureFilesOutsideProduct(const BuildStudyPaths& paths);
  void PreparePackageBuildObservation(const BuildStudyPaths& paths, FrozenBuild& side);
  std::uintmax_t TreeBytes(const std::filesystem::path& path);
  void RemoveBuildSnapshot(const std::filesystem::path& path);
  void RemoveBuildSnapshot(const std::filesystem::path& path, std::error_code& error);
  std::uintmax_t FrozenBuildInputBytes(const BuildStudyPaths& paths, const FrozenBuild& side);
  std::vector<std::string> BuildEnvironment(
    const BuildStudyPaths& paths, bool noCache, bool preparation = false, bool windows = BuildCommandsUseWindowsSyntax()
  );
  BuildCommandResult RequireBuildCommand(
    const BuildStudyPaths& paths,
    const std::vector<std::string>& command,
    bool preparation = false,
    bool noCache = false,
    const std::filesystem::path& directory = {},
    std::vector<std::string>* launchedEnvironment = nullptr,
    bool captureLinkReads = false
  );
  std::vector<std::string> ConfigureWords(const BuildStudyPaths& paths, const FrozenBuild& side, bool noCache);
  std::vector<std::string>
  BuildWords(const BuildStudyPaths& paths, const BuildPlan& plan, bool keepResponseFiles = false);
  std::filesystem::path
  ResolveBuildExecutable(std::string_view word, const std::filesystem::path& directory, bool preserveName = false);
  std::string ComparePackageBuildProducts(const BuildStudyPaths& paths, const FrozenBuild& side);
  int WritePackageBuildArtifactNames(std::span<const std::string_view> args);
  BuildPlan ReadPlan(const BuildStudyPaths& paths, const BuildPlan& recipe);
  void RestoreBuildSnapshot(
    const BuildStudyPaths& paths,
    const std::filesystem::path& snapshot,
    std::uintmax_t copyEstimate = 0
  );
  void ConfigureFrozenBuild(const BuildStudyPaths& paths, FrozenBuild& side);
  void AdmitFrozenBuildPreset(const BuildStudyPaths& paths, FrozenBuild& side);
  std::uintmax_t SaveBuildCaseSnapshots(const BuildStudyPaths& paths, FrozenBuild& side, bool collectReads = false);
  std::string FindSharedIncrementalInput(const std::array<FrozenBuild, 2>& sides, bool header);
  void
  RestoreBuildCaseState(const BuildStudyPaths& paths, const FrozenBuild& side, BuildCase kind, std::string_view change);
  std::string ShowPlan(const BuildStudyPaths& paths, const BuildPlan& plan);
} // namespace benchmark_report
