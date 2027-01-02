// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#what-comes-back
#include "BuildStudy.h"
#include "BuildReadEvidence.h"
#include "BuildWorkspace.h"
#include "PairedRatio.h"
#include <algorithm>
#include <charconv>

#include <cmath>
#include <fstream>
#include <map>
#include <print>
#include <set>
#include <stdexcept>

namespace benchmark_report
{
  namespace
  {
    bool ValidObservation(
      const BuildObservation& observation,
      BuildCase kind,
      bool counted
    )
    {
      if (
        observation.longestChain.size() > observation.steps.size() ||
        std::ranges::any_of(observation.cacheMissFiles, &std::string::empty)
      ) {
        return false;
      }
      for (const auto& step : observation.steps) {
        if (
          step.output.empty() || step.end < step.start ||
          (step.kind == "instrumentation" && step.output != "start_instrument") ||
          (step.kind == "glob check" && !step.output.ends_with("CMakeFiles/cmake.verify_globs"))
        ) {
          return false;
        }
      }
      if (!counted) {
        return true;
      }
      const auto conditions = BuildCaseConditions[static_cast<std::size_t>(kind)];
      const auto& before = observation.cacheBefore.counts;
      const auto& after = observation.cacheAfter.counts;
      const auto& delta = observation.cache;
      const auto agrees = [](auto first, auto last, auto change) {
        return last >= first && last - first == change;
      };
      const auto compiles =
        static_cast<std::uint64_t>(std::ranges::count(observation.steps, "compile", &BuildStep::kind));
      const auto instrumentation =
        static_cast<std::size_t>(std::ranges::count(observation.steps, "instrumentation", &BuildStep::kind));
      const auto globChecks =
        static_cast<std::size_t>(std::ranges::count(observation.steps, "glob check", &BuildStep::kind));
      const auto productSteps = observation.steps.size() - instrumentation - globChecks;
      // Ninja has two phases, the look at its plan and the build, and runs each of the two steps once in either.
      return instrumentation <= 2 && globChecks <= 2 && (!conditions.configure || instrumentation + globChecks == 0) &&
        (productSteps == 0) == (conditions.configure || kind == BuildCase::Unchanged) &&
        agrees(before.hit, after.hit, delta.hit) && agrees(before.miss, after.miss, delta.miss) &&
        agrees(before.uncacheable, after.uncacheable, delta.uncacheable) &&
        (conditions.configure || observation.cacheMissFiles.size() == delta.miss) &&
        (kind != BuildCase::Empty ||
         (observation.cacheBefore.files == 0 && delta.hit == 0 && delta.miss != 0 && delta.miss <= compiles &&
          delta.uncacheable == compiles - delta.miss)) &&
        (kind != BuildCase::Full ||
         (delta.hit != 0 && delta.hit == compiles && delta.miss == 0 && delta.uncacheable == 0));
    }

    bool ValidBuildStudy(
      const BuildStudyResult& result
    )
    {
      if (
        result.experiment.empty() || result.machine.empty() || result.expectedPairs == 0 ||
        (result.packageBuild ? result.expectedPairs != 1 : result.expectedPairs % 2 != 0) ||
        result.expectedMachines == 0 || result.form.empty() ||
        std::ranges::any_of(result.revisions, &std::string::empty) ||
        std::ranges::any_of(result.plans, &std::string::empty)
      ) {
        return false;
      }
      for (std::size_t index = 0; index < result.cases.size(); ++index) {
        const auto& report = result.cases[index];
        if (report.pairs.size() > 2ull * result.expectedPairs) {
          return false;
        }
        unsigned candidateFirst = 0;
        unsigned counted = 0;
        for (const auto& pair : report.pairs) {
          const bool valid = pair.fault.empty();
          if (
            (!result.packageBuild && !pair.packageDifferences.empty()) ||
            std::ranges::any_of(pair.packageDifferences, &std::string::empty) ||
            (valid && (pair.sides[0].empty() || pair.sides[0].size() != pair.sides[1].size()))
          ) {
            return false;
          }
          candidateFirst += valid && pair.candidateFirst;
          counted += valid;
          for (const auto& side : pair.sides) {
            bool elapsed = false;
            for (const auto& observation : side) {
              if (!ValidObservation(observation, static_cast<BuildCase>(index), valid)) {
                return false;
              }
              elapsed |= observation.usage.elapsed != 0;
            }
            if (valid && !elapsed) {
              return false;
            }
          }
        }
        if (
          counted > result.expectedPairs ||
          (report.fault.empty() &&
           (counted != result.expectedPairs || (!result.packageBuild && candidateFirst != counted / 2)))
        ) {
          return false;
        }
      }
      return true;
    }

    bool MatchesSchedule(
      const BuildStudyResult& result,
      const BuildStudySchedule& schedule
    )
    {
      if (!result.finished || result.completedCases.size() != schedule.cases.size()) {
        return false;
      }
      for (std::size_t index = 0; index < schedule.cases.size(); ++index) {
        const auto& [kind, order] = schedule.cases[index];
        if (kind != result.completedCases[index]) {
          return false;
        }
        const auto& reported = result.cases[static_cast<std::size_t>(kind)];
        std::size_t pairIndex = 0;
        unsigned failedAttempts = 0;
        for (const auto& pair : reported.pairs) {
          if (pairIndex == order.size() || pair.candidateFirst != (order[pairIndex] != 0) || failedAttempts >= 2) {
            return false;
          }
          for (const auto& side : pair.sides) {
            if (
              side.size() > schedule.observationsPerSide ||
              (pair.fault.empty() && side.size() != schedule.observationsPerSide)
            ) {
              return false;
            }
          }
          if (pair.fault.empty()) {
            ++pairIndex;
            failedAttempts = 0;
          } else {
            ++failedAttempts;
          }
        }
        if (reported.fault.empty() && (pairIndex != order.size() || failedAttempts != 0)) {
          return false;
        }
      }
      return true;
    }

    const char* Answer(
      Verdict verdict
    )
    {
      switch (verdict) {
      case Verdict::Faster:
        return "faster";
      case Verdict::Slower:
        return "slower";
      case Verdict::AsFast:
        return "as fast (within 2 %)";
      case Verdict::NotDecided:
        return "not decided";
      }
      return "not decided";
    }

    double Total(
      const std::vector<BuildObservation>& observations
    )
    {
      double sum = 0;
      for (const auto& observation : observations) {
        sum += static_cast<double>(observation.usage.elapsed);
      }
      return sum;
    }

    void ShowObservationDelta(
      const BuildObservation& baseline,
      const BuildObservation& candidate
    )
    {
      std::map<std::pair<std::string_view, std::string_view>, std::array<std::vector<std::uint64_t>, 2>> durations;
      const std::array observations{&baseline, &candidate};
      for (std::size_t side = 0; side < observations.size(); ++side) {
        const auto& observation = *observations[side];
        const auto& cache = observation.cache;
        const auto& usage = observation.usage;
        const auto name = side == 0 ? "baseline" : "candidate";
        std::println("    {}: wall {:.6f} s", name, static_cast<double>(usage.elapsed) / 1e9);
        std::println(
          "      cache asked {}, hit {}, missed {}, not cacheable {}",
          cache.hit + cache.miss + cache.uncacheable,
          cache.hit,
          cache.miss,
          cache.uncacheable
        );
        for (const auto& miss : observation.cacheMissFiles) {
          std::println("        cache miss {}", miss);
        }
        std::println("      longest dependency chain {} ms", observation.longest);
        for (const auto& step : observation.longestChain) {
          std::println("        {}", step);
        }
        std::map<std::string_view, std::pair<std::size_t, std::uint64_t>> totals;
        for (const auto& step : observation.steps) {
          const auto duration = step.end - step.start;
          durations[{step.output, step.kind}][side].push_back(duration);
          auto& [count, time] = totals[step.kind];
          ++count;
          time += duration;
        }
        for (const auto& [kind, total] : totals) {
          std::println("      {}: {} output records, {} ms across outputs", kind, total.first, total.second);
        }
      }
      for (const auto& [step, times] : durations) {
        const auto show = [](const std::vector<std::uint64_t>& values) {
          std::string text;
          for (const auto value : values) {
            if (!text.empty()) {
              text += ", ";
            }
            text += std::format("{} ms", value);
          }
          return text.empty() ? std::string("did not run") : text;
        };
        std::println("    {} ({}): baseline {}, candidate {}", step.first, step.second, show(times[0]), show(times[1]));
      }
    }
  } // namespace

  bool ReadBuildStudyResult(
    std::istream& input,
    BuildStudyResult& result
  )
  {
    return ReadBuildStudyRecord(input, result) && ValidBuildStudy(result);
  }

  int ReportBuildStudies(
    std::span<const std::filesystem::path> paths
  )
  {
    std::vector<BuildStudyResult> machines;
    std::vector<BuildDifferenceJudgment> admissions;
    std::set<std::string> names;
    bool invalidReceipt = false;
    std::array<bool, BuildCaseNames.size()> selectedCases{};
    for (const auto& path : paths) {
      std::ifstream input(path, std::ios::binary);
      BuildStudyResult result;
      if (!ReadBuildStudyResult(input, result)) {
        const auto log = path.parent_path() / "command.log";
        std::println(
          stderr,
          "Missing or invalid build benchmark receipt: {}{}",
          path.string(),
          std::filesystem::exists(log) ? "; see " + log.string() : ""
        );
        invalidReceipt = true;
        continue;
      }
      std::ifstream scheduleFile(path.parent_path() / BuildStudyScheduleName, std::ios::binary);
      BuildStudySchedule schedule;
      if (!ReadBuildStudySchedule(scheduleFile, result, schedule) || !MatchesSchedule(result, schedule)) {
        std::println(
          stderr, "Missing or inconsistent build schedule for machine {} at {}", result.machine, path.string()
        );
        invalidReceipt = true;
        continue;
      }
      std::array<bool, BuildCaseNames.size()> scheduledCases{};
      for (const auto& row : schedule.cases) {
        scheduledCases[static_cast<std::size_t>(row.kind)] = true;
      }
      if (machines.empty()) {
        selectedCases = scheduledCases;
      } else if (scheduledCases != selectedCases) {
        std::println(stderr, "Build benchmark machines scheduled different cases");
        return 1;
      }
      if (!result.packageBuild && result.expectedMachines > 1) {
        unsigned slot = 0;
        const auto& name = result.machine;
        const auto parsed = std::from_chars(name.data(), name.data() + name.size(), slot);
        if (
          parsed.ec != std::errc{} || parsed.ptr != name.data() + name.size() || slot == 0 ||
          slot > result.expectedMachines || name != std::to_string(slot)
        ) {
          std::println(stderr, "Build benchmark machine {} is outside its planned roster", name);
          invalidReceipt = true;
          continue;
        }
      }
      if (!names.insert(result.machine).second) {
        std::println(stderr, "Duplicate build benchmark machine {}", result.machine);
        return 1;
      }
      if (!machines.empty()) {
        const auto& reference = machines.front();
        if (
          result.question != reference.question || result.experiment != reference.experiment ||
          result.form != reference.form || result.revisions != reference.revisions ||
          result.expectedPairs != reference.expectedPairs || result.expectedMachines != reference.expectedMachines ||
          result.packageBuild != reference.packageBuild ||
          result.requiresReadEvidence != reference.requiresReadEvidence || result.control != reference.control
        ) {
          std::println(stderr, "Build benchmark receipt belongs to a different question: {}", path.string());
          return 1;
        }
      }
      if (result.requiresReadEvidence) {
        const auto receiptPath = path.parent_path() / "machine-inputs.fb";
        auto admission = ReadBuildMachineAdmission(ReadBuildLog(receiptPath), result);
        if (!admission) {
          std::println(stderr, "Machine {}: {} ({})", result.machine, admission.error(), receiptPath.string());
          invalidReceipt = true;
          continue;
        }
        if (!admissions.empty() && admission->declared != admissions.front().declared) {
          std::println(stderr, "Machine {} used a different comparison declaration", result.machine);
          return 1;
        }
        admissions.push_back(std::move(*admission));
      }
      machines.push_back(std::move(result));
    }
    if (machines.empty()) {
      return 1;
    }
    const auto& reference = machines.front();
    if (machines.size() > reference.expectedMachines) {
      std::println(stderr, "More machines reported than the build benchmark planned");
      return 1;
    }
    const bool completeRoster = !invalidReceipt && machines.size() == reference.expectedMachines;
    struct CaseTotals
    {
      double wall = 0;
      std::uint64_t compiles = 0, hits = 0, misses = 0;
    };
    struct CaseReport
    {
      PairedRatio answer;
      std::size_t machines = 0;
      std::array<CaseTotals, 2> totals;
      std::map<std::string_view, std::array<std::pair<std::size_t, std::uint64_t>, 2>> outputs;
    };
    std::array<CaseReport, BuildCaseNames.size()> summaries;
    const auto includesCase = [&](std::size_t index) {
      return selectedCases[index];
    };
    const auto caseCount = static_cast<unsigned>(std::ranges::count(selectedCases, true));
    const bool control = reference.control;
    bool alarm = false;
    bool measured = false;
    bool incomplete = !completeRoster;
    for (std::size_t index = 0; index < summaries.size(); ++index) {
      if (!includesCase(index)) {
        continue;
      }
      auto& summary = summaries[index];
      std::vector<double> ratios;
      for (const auto& machine : machines) {
        const auto& report = machine.cases[index];
        if (!report.fault.empty()) {
          continue;
        }
        double sum = 0;
        for (const auto& pair : report.pairs) {
          if (!pair.fault.empty()) {
            continue;
          }
          sum += std::log(Total(pair.sides[1])) - std::log(Total(pair.sides[0]));
          for (std::size_t side = 0; side < pair.sides.size(); ++side) {
            auto& totals = summary.totals[side];
            for (const auto& observation : pair.sides[side]) {
              const auto& usage = observation.usage;
              totals.wall += static_cast<double>(usage.elapsed) / 1e9;
              totals.hits += observation.cache.hit;
              totals.misses += observation.cache.miss;
              for (const auto& step : observation.steps) {
                totals.compiles += step.kind == "compile";
                auto& [runs, time] = summary.outputs[step.output][side];
                ++runs;
                time += step.end - step.start;
              }
            }
          }
        }
        ratios.push_back(sum / machine.expectedPairs);
      }
      summary.machines = ratios.size();
      measured |= !ratios.empty();
      if (completeRoster && ratios.size() == reference.expectedMachines) {
        summary.answer = JudgePart(ratios, caseCount);
      } else {
        incomplete = true;
      }
      alarm |= control && (summary.answer.verdict == Verdict::Faster || summary.answer.verdict == Verdict::Slower);
    }
    for (std::size_t index = 0; index < summaries.size(); ++index) {
      if (!includesCase(index) || summaries[index].machines != 0) {
        continue;
      }
      std::println("{} could not be measured on any machine.", BuildCaseNames[index]);
      std::map<std::string_view, std::size_t> reasons;
      for (const auto& machine : machines) {
        ++reasons[machine.cases[index].fault];
      }
      for (const auto& [reason, count] : reasons) {
        std::println("  {} machine(s): {}", count, reason);
      }
    }
    if (!measured) {
      return 1;
    }
    std::println("Build benchmark {} ({})", reference.question, reference.form);
    for (std::size_t machine = 0; machine < admissions.size(); ++machine) {
      const auto& admission = admissions[machine];
      std::println(
        "Machine {} admitted [{}]. Scope: {}.",
        machines[machine].machine,
        DescribeBuildDifferenceLabels(admission.declared),
        admission.attribution
      );
    }
    if (incomplete) {
      std::println("Incomplete benchmark evidence. Only cases with every planned machine can give a verdict.");
    }
    if (alarm) {
      std::println(
        "CONTROL ALARM: the benchmark distinguished a version from itself. Directional verdicts are withheld."
      );
    }
    std::println(
      "Case | Verdict | Candidate change (simultaneous 95% interval) | Machines | Wall s A/B | Compiles A/B | Hits A/B "
      "| Misses A/B"
    );
    const auto percent = [](double ratio) {
      return 100 * (ratio - 1);
    };
    for (std::size_t index = 0; index < summaries.size(); ++index) {
      if (!includesCase(index)) {
        continue;
      }
      const auto& summary = summaries[index];
      const auto& answer = summary.answer;
      const auto& [a, b] = summary.totals;
      const bool complete = completeRoster && summary.machines == reference.expectedMachines;
      const auto interval = !complete || summary.machines < 2 || !std::isfinite(answer.most)
        ? "not known"
        : std::format(
            "{:+.2f}% [{:+.2f}%, {:+.2f}%]", percent(answer.ratio), percent(answer.least), percent(answer.most)
          );
      const auto verdict = alarm ? Verdict::NotDecided : answer.verdict;
      if (summary.machines == 0) {
        std::println("{} | no answer | {} | 0 | — | — | — | —", BuildCaseNames[index], interval);
        continue;
      }
      std::println(
        "{} | {} | {} | {} | {:.6f}/{:.6f} | {}/{} | {}/{} | {}/{}",
        BuildCaseNames[index],
        complete ? Answer(verdict) : "incomplete",
        interval,
        summary.machines,
        a.wall,
        b.wall,
        a.compiles,
        b.compiles,
        a.hits,
        b.hits,
        a.misses,
        b.misses
      );
    }
    if (reference.packageBuild && summaries[static_cast<unsigned>(BuildCase::Uncached)].machines == 1) {
      std::println("one machine gives no build verdict");
    }
    std::println("Counts and wall seconds sum admitted observations.");
    std::println(
      "Ninja commands are checked for built executables and CTest invocations. Configure and script descendants "
      "are not traced."
    );
    std::println("Machines available {} of {}", machines.size(), reference.expectedMachines);
    if (reference.expectedMachines > 1 && !reference.packageBuild) {
      for (unsigned index = 1; index <= reference.expectedMachines; ++index) {
        if (!names.contains(std::to_string(index))) {
          const auto log = paths.front().parent_path().parent_path() / std::format("result-{}/command.log", index);
          std::println(
            "  machine {}: missing receipt ({})",
            index,
            std::filesystem::exists(log) ? "see " + log.string() : "see the workflow job"
          );
        }
      }
    }
    for (const auto& machine : machines) {
      std::println("Machine {} {}", machine.machine, machine.machineDescription);
      std::println("  baseline {}", machine.plans[0]);
      std::println("  candidate {}", machine.plans[1]);
    }
    std::println("\nDiffering Ninja output records summed across admitted pairs (record count and duration in ms)");
    for (std::size_t index = 0; index < summaries.size(); ++index) {
      for (const auto& [output, totals] : summaries[index].outputs) {
        if (totals[0] != totals[1]) {
          std::println(
            "  {} | {} | {} / {} ms -> {} / {} ms",
            BuildCaseNames[index],
            output,
            totals[0].first,
            totals[0].second,
            totals[1].first,
            totals[1].second
          );
        }
      }
    }
    std::println("\nIndividual pairs");
    for (std::size_t index = 0; index < summaries.size(); ++index) {
      if (!includesCase(index) || summaries[index].machines == 0) {
        continue;
      }
      std::println("{}", BuildCaseNames[index]);
      for (const auto& machine : machines) {
        const auto& report = machine.cases[index];
        if (!report.fault.empty()) {
          std::println("  machine {}: no answer ({})", machine.machine, report.fault);
        }
        for (std::size_t pair = 0; pair < report.pairs.size(); ++pair) {
          const auto& evidence = report.pairs[pair];
          std::println(
            "  machine {} pair {}, {} first",
            machine.machine,
            pair + 1,
            evidence.candidateFirst ? "candidate" : "baseline"
          );
          if (!evidence.fault.empty()) {
            std::println("    refused attempt ({})", evidence.fault);
          }
          for (const auto& difference : evidence.packageDifferences) {
            std::println("    {}", difference);
          }
          for (std::size_t repeat = 0; repeat < std::min(evidence.sides[0].size(), evidence.sides[1].size());
               ++repeat) {
            ShowObservationDelta(evidence.sides[0][repeat], evidence.sides[1][repeat]);
          }
        }
      }
    }
    return incomplete || alarm ? 1 : 0;
  }
} // namespace benchmark_report
