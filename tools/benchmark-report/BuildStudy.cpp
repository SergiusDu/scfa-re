// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#the-build-as-the-work
#include "BuildWorkspace.h"
#include "ClangSettingMeanings.h"
#include "ConfiguredActionWords.h"
#include "DriverAnswers.h"
#include "SheetComparison.h"

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <cstdio>
#include <format>
#include <iterator>
#include <optional>
#include <print>
#include <random>
#include <ranges>
#include <set>
#include <stdexcept>
#include <tuple>

namespace benchmark_report
{
  namespace fs = std::filesystem;
  namespace
  {
    bool IsConfiguredCOrCxx(
      const ProgramCommands::Command& command
    )
    {
      return command.ninjaRule.starts_with("C_COMPILER_") || command.ninjaRule.starts_with("CXX_COMPILER_");
    }

    bool JudgeConfiguredActions(
      const BuildStudyPaths& paths,
      std::array<FrozenBuild, 2>& sides,
      const BuildDifferenceQuestion& question,
      std::vector<BuildInputDifference>& settingsObserved
    )
    {
      std::array<std::vector<std::vector<std::string>>, 2> driverWords;
      const auto work = paths.active / "driver-answers";
      for (std::size_t side = 0; side < sides.size(); ++side) {
        RestoreBuildSnapshot(paths, sides[side].saved / "configured");
        fs::create_directory(work);
        const SideFolders folders{paths.binary.string(), paths.source.string()};
        auto& plan = sides[side].plan;
        auto answers =
          AskTheDrivers(plan.commands, folders, work.generic_string(), BuildCommandsUseWindowsSyntax(), &plan.driverPrograms);
        if (!answers) {
          throw std::runtime_error(sides[side].name + " configured driver: " + answers.error());
        }
        driverWords[side] = std::move(*answers);
      }
      RemoveBuildSnapshot(work);
      const auto& baseline = sides[0].plan.commands.commands;
      const auto& candidate = sides[1].plan.commands.commands;
      auto left = baseline.begin(), right = candidate.begin();
      std::set<std::tuple<std::string_view, std::uint32_t, std::uint32_t>> compared;
      std::vector<BuildInputDifference> differences;
      bool comparedCompiler = false;
      const auto compiledSources = [](const auto& commands) {
        std::set<std::string_view> sources;
        for (const auto& command : commands) {
          if (IsConfiguredCOrCxx(command)) {
            sources.insert(command.source);
          }
        }
        return sources;
      };
      const std::array sources{compiledSources(baseline), compiledSources(candidate)};
      while (left != baseline.end() || right != candidate.end()) {
        const bool leftOnly = right == candidate.end() || (left != baseline.end() && left->output < right->output);
        const bool rightOnly = left == baseline.end() || (right != candidate.end() && right->output < left->output);
        if (leftOnly || rightOnly) {
          const auto& command = leftOnly ? *left++ : *right++;
          if (IsConfiguredCOrCxx(command)) {
            differences.push_back(
              {command.output + " has no matching configured compile action",
               LoneCompileKind(command.source, sources[leftOnly ? 1 : 0].contains(command.source)),
               BuildDifferenceEvidence::Observed}
            );
          } else {
            differences.push_back({command.output + " has no matching configured action",
                                   {{BuildDifferenceKind::BuildFiles, {}}}, BuildDifferenceEvidence::Observed});
          }
          continue;
        }
        const bool compile = IsConfiguredCOrCxx(*left) || IsConfiguredCOrCxx(*right);
        comparedCompiler |= compile;
        if (left->source != right->source) {
          differences.push_back(
            {std::format("{} source {} -> {}", left->output, left->source, right->source),
             {{BuildDifferenceKind::Sources, {}}}, BuildDifferenceEvidence::Observed}
          );
        }
        if (left->ninjaRule != right->ninjaRule) {
          differences.push_back({std::format("{} rule {} -> {}", left->output, left->ninjaRule, right->ninjaRule),
                                 {{BuildDifferenceKind::BuildFiles, {}}}, BuildDifferenceEvidence::Observed});
        }
        if (compared.emplace(left->ninjaRule, left->list, right->list).second) {
          auto changed = CompareConfiguredActionWords(
            left->output, left->ninjaRule, sides[0].plan.commands.lists.at(left->list),
            sides[1].plan.commands.lists.at(right->list)
          );
          const auto& before = driverWords[0].at(left->list);
          const auto& after = driverWords[1].at(right->list);
          if (before != after) {
            auto effective =
              CompareClangSettingMeanings(left->output, ClangSettingWords(before), ClangSettingWords(after));
            auto details = CompareConfiguredActionWords(
              left->output + " driver answer", left->ninjaRule, before, after, BuildArgumentOrigin::Driver
            );
            for (const auto* observations : {&effective, &details}) {
              for (const auto& observed : *observations) {
                if (
                  observed.labels.size() == 1 && observed.labels.front().kind == BuildDifferenceKind::Settings &&
                  !observed.labels.front().scope.empty()
                ) {
                  settingsObserved.push_back(observed);
                }
              }
            }
            changed.insert(
              changed.end(), std::make_move_iterator(effective.begin()), std::make_move_iterator(effective.end())
            );
            changed.insert(
              changed.end(), std::make_move_iterator(details.begin()), std::make_move_iterator(details.end())
            );
          }
          differences.insert(
            differences.end(), std::make_move_iterator(changed.begin()), std::make_move_iterator(changed.end())
          );
        }
        ++left;
        ++right;
      }
      if (!comparedCompiler) {
        differences.push_back(
          {"the configured plans have no comparable C or C++ compile actions", {}, BuildDifferenceEvidence::Observed}
        );
      }
      for (const auto& selector : question.selectors) {
        differences.push_back({"machine evidence", {selector}, BuildDifferenceEvidence::PendingRead});
      }
      for (const auto& difference : differences) {
        if (difference.evidence == BuildDifferenceEvidence::Observed) {
          std::println(
            "Configured difference {} [{}]", difference.subject, DescribeBuildDifferenceLabels(difference.labels)
          );
        }
      }
      const auto judgment = JudgeBuildDifferences(question, differences, false);
      if (!judgment.pending.empty()) {
        std::println("Configured reads pending [{}]", DescribeBuildDifferenceLabels(judgment.pending));
      }
      for (const auto& refusal : judgment.refusals) {
        std::println(stderr, "STOP P2 {}", refusal);
      }
      return judgment.refusals.empty();
    }

    std::string_view BuildDifferenceKind(
      const Difference::Kind kind
    )
    {
      switch (kind) {
      case Difference::Kind::Command:
        return "command";
      case Difference::Kind::Word:
        return "build argument";
      case Difference::Kind::Answer:
        return "compiler or linker argument";
      case Difference::Kind::Order:
        return "argument order";
      case Difference::Kind::File:
        return "input bytes";
      case Difference::Kind::Reads:
        return "input membership";
      case Difference::Kind::Result:
        return "output bytes";
      }
      throw std::runtime_error("unknown build difference kind");
    }

    void ShowBuildPlanDifferences(
      std::array<FrozenBuild, 2>& sides
    )
    {
      auto& baseline = sides[0].plan;
      auto& candidate = sides[1].plan;
      const auto tools = [](const auto& plan) {
        return std::tie(plan.ninja, plan.compiler, plan.cCompiler, plan.linker, plan.sdk, plan.cache, plan.targets);
      };
      if (
        !sides[1].option.empty() && tools(baseline) == tools(candidate) &&
        baseline.commands.commands == candidate.commands.commands && baseline.commands.lists == candidate.commands.lists
      ) {
        throw std::runtime_error("--option does not take hold in either product's build plan: " + sides[1].option);
      }
      SheetSide left{std::move(baseline.commands), {}};
      SheetSide right{std::move(candidate.commands), {}};
      left.answers.resize(left.commands.lists.size());
      right.answers.resize(right.commands.lists.size());
      const auto comparison = CompareSides(left, right, {});
      baseline.commands = std::move(left.commands);
      candidate.commands = std::move(right.commands);
      std::println("Build plan differences (baseline -> candidate)");
      if (comparison.differences.empty() && tools(baseline) == tools(candidate)) {
        std::println("  No tool, target or command differences");
      } else {
        const auto showChange = [](std::string_view item, const std::string& first, const std::string& second) {
          if (first != second) {
            std::println("  {} | {} | {}", item, first, second);
          }
        };
        const auto targets = [](const auto& names) {
          return std::accumulate(
            names.begin(), names.end(), std::string{}, [](std::string namesSoFar, const auto& name) {
            return namesSoFar.empty() ? name : std::move(namesSoFar) + ", " + name;
          }
          );
        };
        std::println("  Item | Baseline | Candidate");
        showChange("Ninja", baseline.ninja, candidate.ninja);
        showChange("C compiler", baseline.cCompiler, candidate.cCompiler);
        showChange("C++ compiler", baseline.compiler, candidate.compiler);
        showChange("Linker", baseline.linker, candidate.linker);
        showChange("SDK", baseline.sdk, candidate.sdk);
        showChange("ccache", baseline.cache, candidate.cache);
        showChange("Targets", targets(baseline.targets), targets(candidate.targets));
        const auto shown = [&](const Difference& difference) {
          if (const auto name = difference.text.find(Holds); name != std::string::npos) {
            const auto held = std::string_view(difference.text).substr(0, name + Holds.size());
            const auto other = std::ranges::find_if(comparison.differences, [&](const Difference& one) {
              return one.candidate != difference.candidate && one.kind == difference.kind && one.text.starts_with(held);
            });
            if (other != comparison.differences.end()) {
              return WrittenFileAgainst(difference.text, other->text);
            }
          }
          return difference.text;
        };
        for (const auto& difference : comparison.differences) {
          std::println(
            "  {} | {} | {} ({} commands, e.g. {})",
            BuildDifferenceKind(difference.kind),
            difference.candidate ? "candidate" : "baseline",
            shown(difference),
            difference.commands,
            difference.example
          );
        }
      }
    }
    struct BuildObservationCommandFailed : std::runtime_error
    {
      using std::runtime_error::runtime_error;
    };

    void RecordBuildCaseObservation(
      const BuildStudyPaths& paths,
      const FrozenBuild& side,
      BuildCase kind,
      std::string_view change,
      std::vector<BuildObservation>& observations,
      std::vector<std::string>& packageDifferences
    )
    {
      RestoreBuildCaseState(paths, side, kind, change);
      const bool configures = BuildCaseConditions.at(static_cast<unsigned>(kind)).configure;
      const auto& plan = kind == BuildCase::Uncached ? side.uncached : side.plan;
      auto logBefore = NinjaLog(paths.binary);
      if (!logBefore.empty()) {
        (void)ReadNinjaAppend(logBefore, logBefore, BuildCommandsUseWindowsSyntax());
      }
      const auto cache = [&] {
        return plan.cache.empty() ? CacheSnapshot{}
                                  : ReadCacheSnapshot(RequireBuildCommand(paths, {plan.cache, "--print-stats"}).output);
      };
      const auto before = cache();
      const auto outsideBefore = configures ? ConfigureFilesOutsideProduct(paths) : std::string{};
      const auto configureCacheBefore =
        kind == BuildCase::Reconfigure ? ReadConfigureCache(paths.binary) : plan.cacheVariables;
      const auto cacheLog = [&] {
        const auto log =
          plan.scfaProject ? paths.binary / "record/ccache.log" : paths.active / "ccache-observation.log";
        return ReadBuildLog(log);
      };
      const auto cacheLogBefore = cacheLog();
      if (kind == BuildCase::Empty && before.files != 0) {
        throw BuildCaseStateMismatch("empty cache: store already contained objects");
      }
      const auto run = RunBuildCommand(
        paths.source,
        paths.root / "command.log",
        configures ? ConfigureWords(paths, side, false) : BuildWords(paths, plan),
        BuildEnvironment(paths, kind == BuildCase::Uncached),
        BuildCommandAccounting::Observation
      );
      auto& observation = observations.emplace_back();
      observation.usage = run.usage;
      if (run.status != 0) {
        throw BuildObservationCommandFailed(std::format("{} exited {}\n{}", side.name, run.status, run.output));
      }
      observation.cacheBefore = before;
      observation.cacheAfter = cache();
      observation.cache = SubtractCacheCounts(observation.cacheBefore, observation.cacheAfter);
      observation.steps = ReadNinjaAppend(logBefore, NinjaLog(paths.binary), BuildCommandsUseWindowsSyntax());
      std::vector<std::string> hitSources;
      observation.cacheMissFiles =
        ReadCacheMissFiles(cacheLogBefore, cacheLog(), {paths.binary.string(), paths.source.string()}, &hitSources);
      if (!configures && observation.cacheMissFiles.size() != observation.cache.miss) {
        throw std::runtime_error("ccache miss counters and source records disagree");
      }
      if (configures) {
        if (outsideBefore != ConfigureFilesOutsideProduct(paths)) {
          throw BuildCaseStateMismatch("configure left changed files outside its product folder");
        }
        const auto observed = ReadPlan(paths, side.plan);
        if (observed.cacheVariables != configureCacheBefore) {
          auto expected = configureCacheBefore | std::views::split('\n');
          auto current = observed.cacheVariables | std::views::split('\n');
          const auto [before, after] = std::ranges::mismatch(expected, current, std::ranges::equal);
          const auto name = [](const auto& row, const auto& end) {
            if (row == end) {
              return std::string_view("end of cache");
            }
            const std::string_view entry(*row);
            return entry.substr(0, entry.find_first_of(":="));
          };
          throw BuildCaseStateMismatch(
            std::format(
              "configure changed the expected CMake cache variables ({} -> {})",
              name(before, expected.end()),
              name(after, current.end())
            )
          );
        }
        if (
          !observation.steps.empty() || observed.products != plan.products || observed.cache != plan.cache ||
          observed.commands.startsInstrumentation != plan.commands.startsInstrumentation ||
          observed.commands.commands != plan.commands.commands || observed.commands.lists != plan.commands.lists
        ) {
          throw BuildCaseStateMismatch("configure did not leave the expected Ninja product plan");
        }
      } else {
        ValidateBuildObservation(kind, plan, change, before.files == 0, observation, hitSources);
        if (!side.packageDigests.empty()) {
          const auto difference = ComparePackageBuildProducts(paths, side);
          if (!difference.empty()) {
            packageDifferences.push_back(difference);
            throw BuildCaseStateMismatch("the observed package build changed its outputs" + difference);
          }
        }
      }
    }

    unsigned ParsePositiveBuildCount(
      std::string_view word
    )
    {
      unsigned value = 0;
      const auto result = std::from_chars(word.data(), word.data() + word.size(), value);
      if (result.ec != std::errc{} || result.ptr != word.data() + word.size() || value == 0) {
        throw std::runtime_error("expected a positive count: " + std::string(word));
      }
      return value;
    }

    void MeasurePair(
      const BuildStudyPaths& paths,
      const std::array<FrozenBuild, 2>& sides,
      BuildCase kind,
      std::string_view change,
      BuildPair& pair,
      unsigned observationsPerSide
    )
    {
      for (unsigned observation = 0; observation < observationsPerSide; ++observation) {
        const bool candidateFirst = pair.candidateFirst != (observation % 2 != 0);
        for (const auto side : {std::size_t(candidateFirst), std::size_t(!candidateFirst)}) {
          RecordBuildCaseObservation(paths, sides[side], kind, change, pair.sides[side], pair.packageDifferences);
        }
      }
    }

    bool MeasureBuildPairWithStateRetry(
      const BuildStudyPaths& paths,
      const std::array<FrozenBuild, 2>& sides,
      BuildCase kind,
      std::string_view change,
      bool candidateFirst,
      BuildCaseResult& report,
      unsigned observationsPerSide
    )
    {
      for (const bool retry : {false, true}) {
        auto& pair = report.pairs.emplace_back();
        pair.candidateFirst = candidateFirst;
        try {
          MeasurePair(paths, sides, kind, change, pair, observationsPerSide);
          return true;
        } catch (const BuildCaseStateMismatch& error) {
          pair.fault = error.what();
          if (!retry) {
            std::println(stderr, "{} retry: {}", BuildCaseNames[static_cast<unsigned>(kind)], pair.fault);
            continue;
          }
        } catch (const BuildObservationCommandFailed& error) {
          report.fault = pair.fault = error.what();
          std::println(stderr, "{} refused: {}", BuildCaseNames[static_cast<unsigned>(kind)], pair.fault);
          return false;
        } catch (const std::exception& error) {
          pair.fault = error.what();
        }
        report.fault = pair.fault;
        std::println(stderr, "{} refused: {}", BuildCaseNames[static_cast<unsigned>(kind)], pair.fault);
        return true;
      }
      return true;
    }

    std::vector<BuildCase> RequestedBuildCases()
    {
      const auto request = BuildEnvironmentValue("SCFA_BUILD_BENCHMARK_CASES");
      if (!request || request->empty()) {
        return {BuildCase::Uncached, BuildCase::Source};
      }
      std::vector<BuildCase> cases;
      for (const auto field : std::string_view(*request) | std::views::split(',')) {
        const std::string_view argument(field);
        const auto row = std::ranges::find(BuildCaseConditions, argument, &BuildCaseCondition::argument);
        if (row == BuildCaseConditions.end() || std::ranges::contains(cases, row->kind)) {
          throw std::runtime_error(std::format("unknown or repeated build case {:?}", argument));
        }
        cases.push_back(row->kind);
      }
      return cases;
    }

    BuildStudySchedule ScheduleBuildCases(
      const BuildStudyResult& result,
      unsigned observationsPerSide,
      std::span<const BuildCase> cases = {}
    )
    {
      BuildStudySchedule schedule;
      schedule.observationsPerSide = observationsPerSide;
      std::mt19937 random(std::random_device{}());
      if (result.packageBuild) {
        schedule.cases.push_back({BuildCase::Uncached, {std::bernoulli_distribution{}(random)}});
        return schedule;
      }
      schedule.cases.reserve(cases.size());
      for (const auto kind : cases) {
        auto& row = schedule.cases.emplace_back(BuildCaseSchedule{kind, {}});
        row.candidateFirst.resize(result.expectedPairs);
        std::fill_n(row.candidateFirst.begin(), result.expectedPairs / 2, std::uint8_t{1});
        std::ranges::shuffle(row.candidateFirst, random);
      }
      return schedule;
    }

    void MeasureCases(
      const BuildStudyPaths& paths,
      const std::array<FrozenBuild, 2>& sides,
      BuildStudyResult& result,
      const BuildStudySchedule& schedule,
      std::string_view source,
      std::string_view header
    )
    {
      for (const auto& [kind, order] : schedule.cases) {
        const auto number = static_cast<std::size_t>(kind);
        auto& report = result.cases[number];
        result.completedCases.push_back(kind);
        report.fault.clear();
        std::println("Build case {}", BuildCaseNames[number]);
        if (
          (kind == BuildCase::Empty || kind == BuildCase::Full) &&
          (sides[0].plan.cache.empty() || sides[1].plan.cache.empty())
        ) {
          report.fault =
            sides[0].plan.cache.empty() ? "baseline has no compile cache" : "candidate has no compile cache";
          WriteBuildStudyResult(paths.root / BuildStudyReceiptName, result);
          continue;
        }
        const auto change = kind == BuildCase::Source ? source
          : kind == BuildCase::Header                 ? header
                                                      : std::string_view{};
        if ((kind == BuildCase::Source || kind == BuildCase::Header) && change.empty()) {
          report.fault = "no shared input of this kind reaches both products";
          WriteBuildStudyResult(paths.root / BuildStudyReceiptName, result);
          continue;
        }
        for (const auto candidateFirst : order) {
          if (!MeasureBuildPairWithStateRetry(
                paths, sides, kind, change, candidateFirst != 0, report, schedule.observationsPerSide
              )) {
            WriteBuildStudyResult(paths.root / BuildStudyReceiptName, result);
            return;
          }
          if (!report.fault.empty()) {
            break;
          }
        }
        WriteBuildStudyResult(paths.root / BuildStudyReceiptName, result);
      }
    }

    struct BuildSnapshotCleanup
    {
      fs::path root;

      ~BuildSnapshotCleanup()
      {
        for (const auto* directory : {"active", "baseline", "candidate"}) {
          std::error_code error;
          RemoveBuildSnapshot(root / directory, error);
          if (error) {
            std::fprintf(stderr, "Cannot remove build snapshots in %s: %s\n", directory, error.message().c_str());
          }
        }
      }
    };
  } // namespace

  int RunBuildStudy(
    std::span<const std::string_view> args,
    unsigned observationsPerSide,
    std::string_view reporter
  )
  {
    try {
      std::optional<BuildDifferenceQuestion> declared;
      for (const auto boundary : {12u, 13u}) {
        if (
          args.size() > boundary &&
          (args[boundary] == "--differs" || args[boundary] == "--same" || args[boundary] == "--option")
        ) {
          declared = ParseBuildDifferenceQuestion(args.subspan(boundary));
          args = args.first(boundary);
          break;
        }
      }
      const bool packageBuild = args.size() == 16;
      const auto selectedCases = packageBuild ? std::vector<BuildCase>{} : RequestedBuildCases();
      const bool deferredCheckouts = args.size() == 13;
      if (args.size() != 12 && !packageBuild && !deferredCheckouts) {
        throw std::runtime_error(
          "build-study expects CMake, preset reader, result folder, form, pairs, jobs, machine, "
          "two revisions, option, and two frozen checkouts"
        );
      }
      const fs::path root = fs::absolute(args[2]);
      if (!fs::create_directory(root)) {
        throw std::runtime_error("build benchmark folder already exists: " + root.string());
      }
      const BuildSnapshotCleanup cleanup{root};
      const auto active = root / "active";
      const auto source = active / "checkout";
      const bool sheetOnly = BuildEnvironmentValue("SCFA_BUILD_BENCHMARK_SHEET_ONLY").has_value();
      BuildStudyPaths paths{
        root,
        active,
        source,
        source / "build/benchmark-product",
        std::string(args[0]),
        std::string(args[1]),
        std::string(args[3]),
        std::to_string(ParsePositiveBuildCount(args[5])),
        BuildEnvironmentValue("SCFA_BUILD_BENCHMARK_HOST").value_or(""),
        packageBuild ? std::string(args[12]) : "",
        packageBuild ? std::string(args[13]) : "",
        declared.has_value() && !sheetOnly,
        !sheetOnly && std::ranges::contains(selectedCases, BuildCase::Configure)
      };
      if (paths.recordBuildReads) {
        if (reporter.empty()) {
          throw std::runtime_error("link evidence needs the benchmark reporter's executable path");
        }
        paths.nativeLinkRecorder = fs::absolute(reporter);
        if (BuildCommandsUseWindowsSyntax()) {
          fs::copy_file(paths.nativeLinkRecorder, root / "benchmark-link-record.exe");
          paths.nativeLinkRecorder = root / "benchmark-link-record.exe";
        }
      }
      BuildStudyResult result;
      result.packageBuild = packageBuild;
      result.requiresReadEvidence = declared.has_value();
      for (auto& buildCase : result.cases) {
        buildCase.fault = "case not reached on this machine";
      }
      result.expectedPairs = ParsePositiveBuildCount(args[4]);
      if (packageBuild ? result.expectedPairs != 1 : result.expectedPairs % 2 != 0) {
        throw std::runtime_error(
          "build benchmark needs one pair for a package or an even number for the build subject"
        );
      }
      result.expectedMachines =
        ParsePositiveBuildCount(BuildEnvironmentValue("SCFA_BUILD_BENCHMARK_MACHINES").value_or("1"));
      result.form = args[3];
      result.machine = args[6];
      result.experiment = BuildEnvironmentValue("SCFA_BUILD_BENCHMARK_EXPERIMENT").value_or(root.string());
      result.machineDescription = BuildEnvironmentValue("SCFA_BUILD_BENCHMARK_MACHINE_DESCRIPTION").value_or("");
      result.revisions = {std::string(args[7]), std::string(args[8])};
      result.control = declared ? declared->selectors.empty() : args[7] == args[8] && args[9].empty();
      result.question =
        args[9].empty() ? result.revisions[0] + " against " + result.revisions[1] : std::string(args[9]);
      std::array<FrozenBuild, 2> sides{
        {{deferredCheckouts ? fs::path{} : fs::absolute(args[10]),
          root / "baseline",
          "baseline",
          {},
          {},
          {},
          packageBuild ? fs::absolute(args[14]) : fs::path{},
          deferredCheckouts ? result.revisions[0] : "",
          deferredCheckouts ? fs::absolute(args[12]) : fs::path{}},
         {deferredCheckouts ? fs::path{} : fs::absolute(args[11]),
          root / "candidate",
          "candidate",
          std::string(args[9]),
          {},
          {},
          packageBuild ? fs::absolute(args[15]) : fs::path{},
          deferredCheckouts ? result.revisions[1] : "",
          deferredCheckouts ? fs::absolute(args[12]) : fs::path{}}}
      };
      if (packageBuild) {
        auto& report = result.cases[static_cast<unsigned>(BuildCase::Uncached)];
        result.plans.fill("plan unavailable");
        const auto schedule = ScheduleBuildCases(result, observationsPerSide);
        WriteBuildStudySchedule(root / BuildStudyScheduleName, result, schedule);
        try {
          std::string packageDifferences;
          for (std::size_t side = 0; side < sides.size(); ++side) {
            if (
              side == 1 &&
              !HasBuildSnapshotSpace(
                fs::space(root).available, std::max(TreeBytes(sides[0].saved), TreeBytes(sides[1].input)), 2
              )
            ) {
              throw std::runtime_error("insufficient space for the candidate's configured snapshot and active tree");
            }
            try {
              ConfigureFrozenBuild(paths, sides[side]);
              RestoreBuildSnapshot(paths, sides[side].saved / "uncached");
              result.plans[side] = ShowPlan(paths, sides[side].uncached);
              PreparePackageBuildObservation(paths, sides[side]);
              packageDifferences += ComparePackageBuildProducts(paths, sides[side]);
            } catch (const std::exception& error) {
              throw std::runtime_error(sides[side].name + ": " + error.what());
            }
          }
          if (!packageDifferences.empty()) {
            throw std::runtime_error("package rebuild refused before measuring" + packageDifferences);
          }
          report.fault.clear();
          MeasureBuildPairWithStateRetry(
            paths,
            sides,
            BuildCase::Uncached,
            {},
            schedule.cases.front().candidateFirst.front() != 0,
            report,
            schedule.observationsPerSide
          );
        } catch (const std::exception& error) {
          report.fault = error.what();
        }
        result.finished = true;
        result.completedCases.push_back(BuildCase::Uncached);
        WriteBuildStudyResult(root / PackageBuildReceiptName, result);
        return report.fault.empty() ? 0 : 1;
      }
      std::array<std::uintmax_t, 2> bytes{};
      std::println(
        "Build scratch at {}: frozen sources, private stores, Ninja outputs, logs and receipts.", root.string()
      );
      std::fflush(stdout);
      for (std::size_t side = 0; side < sides.size(); ++side) {
        try {
          const auto estimate = std::max(bytes[0], FrozenBuildInputBytes(paths, sides[side]));
          if (!HasBuildSnapshotSpace(fs::space(root).available, estimate, sheetOnly ? 2 : 5)) {
            throw std::runtime_error("insufficient space for " + sides[side].name + " snapshots and active tree");
          }
          AdmitFrozenBuildPreset(paths, sides[side]);
          bytes[side] = estimate;
        } catch (const std::exception& error) {
          std::println(stderr, "STOP P0 preset {} {}\n{}", sides[side].name, result.revisions[side], error.what());
          return 1;
        }
      }
      bool planFailed = false;
      for (std::size_t side = 0; side < sides.size(); ++side) {
        try {
          ConfigureFrozenBuild(paths, sides[side]);
          result.plans[side] = ShowPlan(paths, sides[side].plan);
          std::println("{} {}", sides[side].name, result.plans[side]);
          fs::rename(paths.active, sides[side].saved / "configured");
        } catch (const std::exception& error) {
          std::println(
            stderr,
            "STOP P2 configure-plan {} {}: needed a valid configure and product plan, next repair this revision\n{}",
            sides[side].name,
            result.revisions[side],
            error.what()
          );
          planFailed = true;
        }
      }
      if (planFailed) {
        return 1;
      }
      if (sides[0].plan.products != sides[1].plan.products) {
        std::println(
          stderr,
          "STOP P2 configure-plan both products: found different executable products, needed matching products, next "
          "choose matching forms"
        );
        return 1;
      }
      ShowBuildPlanDifferences(sides);
      std::vector<BuildInputDifference> configuredSettings;
      if (declared && !JudgeConfiguredActions(paths, sides, *declared, configuredSettings)) {
        return 1;
      }
      if (!sheetOnly) {
        for (std::size_t side = 0; side < sides.size(); ++side) {
          try {
            bytes[side] = SaveBuildCaseSnapshots(paths, sides[side], declared.has_value());
          } catch (const std::exception& error) {
            if (!declared) {
              throw;
            }
            throw std::runtime_error(std::format("STOP P3 {} {}", sides[side].name, error.what()));
          }
          result.plans[side] += std::format(
            "; {} dependency index(es)",
            sides[side].plan.dependencyIndex == sides[side].uncached.dependencyIndex ? 1 : 2
          );
        }
      }
      if (declared && !sheetOnly) {
        try {
          auto differences = CompareBuildReads(sides[0].reads, sides[1].reads);
          auto uncachedDifferences = CompareBuildReads(sides[0].uncachedReads, sides[1].uncachedReads);
          for (auto& difference : uncachedDifferences) {
            difference.subject.insert(0, "uncached: ");
          }
          differences.insert(
            differences.end(),
            std::make_move_iterator(uncachedDifferences.begin()),
            std::make_move_iterator(uncachedDifferences.end())
          );
          differences.insert(differences.end(), configuredSettings.begin(), configuredSettings.end());
          const auto judgment = JudgeBuildDifferences(*declared, differences, true);
          for (const auto& refusal : judgment.refusals) {
            std::println(stderr, "STOP P3 {}", refusal);
          }
          if (!judgment.refusals.empty()) {
            return 1;
          }
          const SideFolders folders{paths.binary.string(), paths.source.string()};
          for (const auto& side : sides) {
            RestoreBuildSnapshot(paths, side.saved / "finished");
            VerifyBuildProgramDigests(side.reads, folders);
          }
          WriteBuildMachineReadReceipt(
            root / "machine-inputs.fb",
            result,
            sides[0].reads,
            sides[1].reads,
            sides[0].uncachedReads,
            sides[1].uncachedReads,
            *declared,
            differences
          );
          std::println("Machine input admission verified");
          for (std::size_t side = 0; side < sides.size(); ++side) {
            result.plans[side] += std::format(
              "; machine inputs admitted ({} entries, {} bytes)",
              sides[side].reads.entries.size(),
              sides[side].reads.fileBytes
            );
          }
        } catch (const std::exception& error) {
          throw std::runtime_error(std::format("STOP P3 {}", error.what()));
        }
      }
      std::println(
        "Build benchmark form {}, {} machines planned, {} pairs per case, {} cases",
        result.form,
        result.expectedMachines,
        result.expectedPairs,
        selectedCases.size()
      );
      for (const auto kind : selectedCases) {
        std::println("  {}", BuildCaseNames[static_cast<std::size_t>(kind)]);
      }
      std::fflush(stdout);
      if (!sheetOnly) {
        if (fs::space(root).available < std::max(bytes[0], bytes[1])) {
          throw std::runtime_error("insufficient space for the active tree beside the retained snapshots");
        }
        std::println("Preflight storage per tree: baseline {} B, candidate {} B.", bytes[0], bytes[1]);
        std::fflush(stdout);
        if (!BuildEnvironmentValue("SCFA_BUILD_BENCHMARK_PREFLIGHT")) {
          const auto schedule = ScheduleBuildCases(result, observationsPerSide, selectedCases);
          WriteBuildStudySchedule(root / BuildStudyScheduleName, result, schedule);
          WriteBuildStudyResult(root / BuildStudyReceiptName, result);
          MeasureCases(
            paths,
            sides,
            result,
            schedule,
            std::ranges::contains(selectedCases, BuildCase::Source) ? FindSharedIncrementalInput(sides, false) : "",
            std::ranges::contains(selectedCases, BuildCase::Header) ? FindSharedIncrementalInput(sides, true) : ""
          );
          result.finished = true;
          WriteBuildStudyResult(root / BuildStudyReceiptName, result);
          bool caseFailed = false;
          for (const auto kind : selectedCases) {
            if (const auto& fault = result.cases[static_cast<std::size_t>(kind)].fault; !fault.empty()) {
              std::println(stderr, "STOP case {}: {}", BuildCaseNames[static_cast<std::size_t>(kind)], fault);
              caseFailed = true;
            }
          }
          if (caseFailed) {
            return 1;
          }
        }
      }
      return 0;
    } catch (const std::exception& error) {
      std::fflush(stdout); // or the cause stands in the middle of the list of differences
      std::println(stderr, "Build benchmark refused: {}", error.what());
      return 1;
    }
  }
} // namespace benchmark_report
