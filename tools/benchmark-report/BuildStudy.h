// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <istream>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace benchmark_report
{
  enum class BuildCase : unsigned
  {
    Configure,
    Reconfigure,
    Uncached,
    Empty,
    Full,
    Unchanged,
    Source,
    Header,
    Link,
    Count
  };

  struct BuildCaseCondition
  {
    constexpr BuildCaseCondition(
      BuildCase caseId,
      std::string_view caseName,
      std::string_view caseArgument,
      std::string_view startingSnapshot,
      bool configures,
      bool runsAllCommands,
      bool usesCompileCache
    )
      : kind(caseId)
      , name(caseName)
      , argument(caseArgument)
      , snapshot(startingSnapshot)
      , configure(configures)
      , allCommands(runsAllCommands)
      , usesCache(usesCompileCache)
    {}

    BuildCase kind;
    std::string_view name;
    std::string_view argument;
    std::string_view snapshot;
    bool configure;
    bool allCommands;
    bool usesCache;
  };

  inline constexpr auto BuildCaseConditions = std::to_array<BuildCaseCondition>(
    {{BuildCase::Configure, "configure", "configure", "configure-ready", true, false, false},
     {BuildCase::Reconfigure, "configure again", "reconfigure", "finished", true, false, false},
     {BuildCase::Uncached, "all, no cache", "uncached", "uncached", false, true, false},
     {BuildCase::Empty, "all, empty cache", "empty", "configured", false, true, true},
     {BuildCase::Full, "all, full cache", "full", "finished", false, true, true},
     {BuildCase::Unchanged, "nothing changed", "unchanged", "finished", false, false, false},
     {BuildCase::Source, "one source", "source", "finished", false, false, true},
     {BuildCase::Header, "one header", "header", "finished", false, false, true},
     {BuildCase::Link, "link", "link", "finished", false, false, false}}
  );
  static_assert(
    [] {
      if (BuildCaseConditions.size() != static_cast<unsigned>(BuildCase::Count)) {
        return false;
      }
      for (std::size_t row = 0; row < BuildCaseConditions.size(); ++row) {
        const auto& condition = BuildCaseConditions[row];
        if (
          static_cast<std::size_t>(condition.kind) != row || condition.name.empty() || condition.argument.empty() ||
          condition.snapshot.empty()
        ) {
          return false;
        }
      }
      return true;
    }(),
    "Give every build benchmark case a row in enum order with its name, starting snapshot and evidence requirements."
  );

  inline constexpr auto BuildCaseNames = [] {
    std::array<std::string_view, BuildCaseConditions.size()> names{};
    for (std::size_t at = 0; at < names.size(); ++at) {
      names[at] = BuildCaseConditions[at].name;
    }
    return names;
  }();

  struct BuildUsage
  {
    std::uint64_t elapsed = 0;
  };

  struct CacheCounts
  {
    std::uint64_t hit = 0;
    std::uint64_t miss = 0;
    std::uint64_t uncacheable = 0;
  };

  struct CacheSnapshot
  {
    std::uint64_t files = 0;
    CacheCounts counts;
  };

  struct BuildStep
  {
    std::string output;
    std::string kind;
    std::uint64_t start = 0;
    std::uint64_t end = 0;
    std::int64_t mtime = 0;
    std::uint64_t commandHash = 0;
  };

  struct BuildObservation
  {
    BuildUsage usage;
    CacheCounts cache;
    CacheSnapshot cacheBefore, cacheAfter;
    std::uint64_t longest = 0;
    std::vector<BuildStep> steps;
    std::vector<std::string> longestChain;
    std::vector<std::string> cacheMissFiles;
  };

  struct BuildPair
  {
    bool candidateFirst = false;
    std::string fault;
    std::array<std::vector<BuildObservation>, 2> sides;
    std::vector<std::string> packageDifferences;
  };

  struct BuildCaseResult
  {
    std::string fault;
    std::vector<BuildPair> pairs;
  };

  inline constexpr std::string_view BuildStudyReceiptName = "build-study.fb";
  inline constexpr std::string_view PackageBuildReceiptName = "build-result.fb";
  inline constexpr std::string_view BuildStudyScheduleName = "build-schedule.fb";

  struct BuildStudyResult
  {
    std::string question, experiment, machine, machineDescription, form;
    std::array<std::string, 2> revisions, plans;
    unsigned expectedPairs = 0;
    unsigned expectedMachines = 0;
    bool packageBuild = false;
    std::array<BuildCaseResult, BuildCaseNames.size()> cases;
    bool finished = false;
    std::vector<BuildCase> completedCases;
    bool requiresReadEvidence = false;
    bool control = false;
  };

  struct BuildCaseSchedule
  {
    BuildCase kind;
    std::vector<std::uint8_t> candidateFirst;
  };

  struct BuildStudySchedule
  {
    unsigned observationsPerSide = 0;
    std::vector<BuildCaseSchedule> cases;
  };

  int RunBuildStudy(
    std::span<const std::string_view> args,
    unsigned observationsPerSide = 1,
    std::string_view reporter = {}
  );
  bool ReadBuildStudyRecord(std::istream& input, BuildStudyResult& result);
  bool ReadBuildStudySchedule(std::istream& input, const BuildStudyResult& result, BuildStudySchedule& schedule);
  void WriteBuildStudySchedule(
    const std::filesystem::path& file,
    const BuildStudyResult& result,
    const BuildStudySchedule& schedule
  );
  bool ReadBuildStudyResult(std::istream& input, BuildStudyResult& result);
  void WriteBuildStudyResult(const std::filesystem::path& path, const BuildStudyResult& result);
  int ReportBuildStudies(std::span<const std::filesystem::path> paths);
} // namespace benchmark_report
