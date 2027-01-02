// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "BuildStudy.h"
#include "ProgramCommands.h"
#include <memory>
#include <stdexcept>
#include <unordered_map>

namespace benchmark_report
{
  struct BuildCaseStateMismatch : std::runtime_error
  {
    using std::runtime_error::runtime_error;
  };

  struct BuildDependencyIndex
  {
    std::unordered_map<std::string, std::size_t> outputIndex;
    std::vector<std::size_t> successorOffsets;
    std::vector<std::size_t> successors;
    std::vector<std::size_t> dependencyOrder;

    [[nodiscard]] std::span<const std::size_t> Successors(
      std::size_t command
    ) const
    {
      return std::span(successors)
        .subspan(successorOffsets[command], successorOffsets[command + 1] - successorOffsets[command]);
    }
  };

  struct BuildPlan
  {
    ProgramCommands commands;
    std::vector<std::string> products;
    std::unordered_map<std::string, std::uint64_t> commandHashes;
    std::string cacheVariables;
    std::string binaryPrefix;
    std::map<std::string, std::vector<std::string>, std::less<>> headerUsers;
    std::string configurePreset, buildPreset, ninja, cache, compiler, cCompiler, linker, sdk;
    std::vector<std::string> targets;
    std::vector<std::filesystem::path> plannedPrograms;
    std::vector<std::filesystem::path> responseFiles;
    std::vector<std::vector<std::string>> driverPrograms;
    bool scfaProject = false;         ///< configured as the engine: it has the project's record and cache switches
    bool takesOptionOverride = false; ///< its source knows SCFA_OPTION_OVERRIDE; asked before any configure
    bool leavesCommitOut = false;     ///< its source knows SCFA_COMMIT_LEFT_OUT; an older one refuses the switch
    std::string ctest;
    std::shared_ptr<const BuildDependencyIndex> dependencyIndex;
  };

  bool IsNinjaCompile(const ProgramCommands::Command& step);
  void IndexBuildPlan(BuildPlan& plan, const BuildPlan* indexedRecipe = nullptr);
  std::vector<BuildStep> ReadNinjaAppend(std::string_view before, std::string_view after, bool windows);
  CacheSnapshot ReadCacheSnapshot(std::string_view stats);
  CacheCounts SubtractCacheCounts(const CacheSnapshot& before, const CacheSnapshot& after);
  std::vector<std::string> ReadCacheMissFiles(
    std::string_view before,
    std::string_view after,
    const SideFolders& folders,
    std::vector<std::string>* hits = nullptr
  );
  struct NinjaDependencyRecord;
  void ReadBuildHeaderUsers(
    BuildPlan& plan,
    std::span<const NinjaDependencyRecord> dependencies,
    const SideFolders& folders,
    bool windows
  );
  /// Whether Ninja runs this step of CMake's own in each of its phases, so that one build has two records of it: first it
  /// sees whether its plan is still true, then it reads the plan again and builds.
  bool RunsInEachNinjaPhase(const BuildPlan& plan, std::string_view output);
  /// Whether the entry <field> of CMake's cache names a program that the build can start.
  bool CacheNamesProgram(std::string_view field, std::string_view value);
  /// Keeps which command made each file of the first whole build; the timed builds are held against it.
  void KeepPreparedCommandHashes(BuildPlan& plan, std::span<const BuildStep> steps);
  void ValidateBuildObservation(
    BuildCase kind,
    const BuildPlan& plan,
    std::string_view change,
    bool cacheWasEmpty,
    BuildObservation& observation,
    std::span<const std::string> hitSources = {}
  );
  bool HasBuildSnapshotSpace(std::uintmax_t free, std::uintmax_t tree, unsigned copies);
} // namespace benchmark_report
