// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#question-plan-and-evidence
#include "BuildStudy.h"
#include "BuildRecordIO.h"
#include "files-read-record_generated.h"

#include <algorithm>
#include <array>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace benchmark_report
{
  namespace
  {
    constexpr char BuildStudyRecordIdentifier[] = "SBST";
    constexpr char BuildScheduleIdentifier[] = "SBSC";
    constexpr std::uint32_t BuildStudyRecordVersion = 1;
    constexpr std::array<std::string_view, 6> BuildStepNames{
      "", "compile", "link", "build step", "instrumentation", "glob check"
    };
    static_assert(BuildStepNames.size() == static_cast<std::size_t>(record::ObservedBuildStep::MAX) + 1);

    template <typename Table, typename Rows, typename WriteRow>
    auto WriteStudyRows(
      flatbuffers::FlatBufferBuilder& buffer,
      const Rows& rows,
      const WriteRow& write
    )
    {
      std::vector<flatbuffers::Offset<Table>> offsets;
      offsets.reserve(rows.size());
      for (const auto& row : rows) {
        offsets.push_back(write(row));
      }
      return buffer.CreateVector(offsets);
    }

    record::CompileCacheCounters CacheCounters(
      const CacheCounts& counts
    )
    {
      return {counts.hit, counts.miss, counts.uncacheable};
    }

    CacheCounts ReadCacheCounters(
      const record::CompileCacheCounters& counts
    )
    {
      return {counts.hits(), counts.misses(), counts.uncacheable()};
    }

    auto WriteObservation(
      flatbuffers::FlatBufferBuilder& buffer,
      const BuildObservation& observation
    )
    {
      const auto& usage = observation.usage;
      const record::BuildCounters counters(usage.elapsed, 0, 0, -1, -1, 0, 0, record::ObservedMemorySource::Unknown);
      const auto cache = CacheCounters(observation.cache);
      const auto snapshot = [&](const CacheSnapshot& value) {
        const auto counts = CacheCounters(value.counts);
        return record::CreateCompileCacheSnapshot(buffer, value.files, &counts);
      };
      const auto steps = WriteStudyRows<record::BuildStepObservation>(buffer, observation.steps, [&](const auto& step) {
        const auto kind = std::ranges::find(BuildStepNames, step.kind);
        if (kind == BuildStepNames.end()) {
          throw std::runtime_error("unknown observed Ninja step kind");
        }
        return record::CreateBuildStepObservation(
          buffer,
          buffer.CreateString(step.output),
          static_cast<record::ObservedBuildStep>(kind - BuildStepNames.begin()),
          step.start,
          step.end,
          step.mtime,
          step.commandHash
        );
      });
      return record::CreateBuildObservation(
        buffer,
        &counters,
        &cache,
        snapshot(observation.cacheBefore),
        snapshot(observation.cacheAfter),
        observation.longest,
        steps,
        buffer.CreateVectorOfStrings(observation.longestChain),
        buffer.CreateVectorOfStrings(observation.cacheMissFiles)
      );
    }

    bool ReadObservation(
      const record::BuildObservation& row,
      BuildObservation& observation
    )
    {
      const auto& usage = *row.usage();
      if (usage.memory_source() > record::ObservedMemorySource::MAX) {
        return false;
      }
      observation.usage.elapsed = usage.elapsed();
      observation.cache = ReadCacheCounters(*row.cache());
      const auto snapshot = [](const record::CompileCacheSnapshot& value) {
        return CacheSnapshot{value.files(), ReadCacheCounters(*value.counters())};
      };
      observation.cacheBefore = snapshot(*row.cache_before());
      observation.cacheAfter = snapshot(*row.cache_after());
      observation.longest = row.longest();
      observation.steps.reserve(row.steps()->size());
      for (const auto* step : *row.steps()) {
        const auto kind = static_cast<std::size_t>(step->kind());
        if (kind >= BuildStepNames.size()) {
          return false;
        }
        observation.steps.push_back(
          {step->output()->str(),
           std::string(BuildStepNames[kind]),
           step->start(),
           step->end(),
           step->modified(),
           step->command_hash()}
        );
      }
      observation.longestChain.reserve(row.longest_chain()->size());
      for (const auto* step : *row.longest_chain()) {
        observation.longestChain.push_back(step->str());
      }
      observation.cacheMissFiles.reserve(row.cache_miss_files()->size());
      for (const auto* file : *row.cache_miss_files()) {
        observation.cacheMissFiles.push_back(file->str());
      }
      return true;
    }
  } // namespace

  bool ReadBuildStudyRecord(
    std::istream& input,
    BuildStudyResult& result
  )
  {
    const auto bytes = ReadVerifiedBuildRecord<record::BuildStudyReceipt>(input, BuildStudyRecordIdentifier);
    if (bytes.empty()) {
      return false;
    }
    const auto& receipt = *flatbuffers::GetSizePrefixedRoot<record::BuildStudyReceipt>(bytes.data());
    if (receipt.version() != BuildStudyRecordVersion || receipt.cases()->size() != result.cases.size()) {
      return false;
    }
    BuildStudyResult received;
    received.question = receipt.question()->str();
    received.experiment = receipt.experiment()->str();
    received.machine = receipt.machine()->str();
    received.machineDescription = receipt.machine_description()->str();
    received.form = receipt.form()->str();
    received.revisions = {receipt.baseline_revision()->str(), receipt.candidate_revision()->str()};
    received.plans = {receipt.baseline_plan()->str(), receipt.candidate_plan()->str()};
    received.expectedPairs = receipt.pairs();
    received.expectedMachines = receipt.machines();
    received.packageBuild = receipt.package_build();
    received.requiresReadEvidence = receipt.requires_read_evidence();
    received.control = receipt.control();
    received.finished = receipt.finished();
    for (const auto index : *receipt.completed_cases()) {
      if (index >= received.cases.size()) {
        return false;
      }
      received.completedCases.push_back(static_cast<BuildCase>(index));
    }
    for (std::size_t index = 0; index < received.cases.size(); ++index) {
      auto& buildCase = received.cases[index];
      const auto& row = *receipt.cases()->Get(static_cast<flatbuffers::uoffset_t>(index));
      buildCase.fault = row.fault()->str();
      buildCase.pairs.reserve(row.pairs()->size());
      for (const auto* observed : *row.pairs()) {
        auto& pair = buildCase.pairs.emplace_back();
        pair.candidateFirst = observed->candidate_first();
        pair.fault = observed->fault()->str();
        pair.packageDifferences.reserve(observed->package_differences()->size());
        for (const auto* difference : *observed->package_differences()) {
          pair.packageDifferences.push_back(difference->str());
        }
        const std::array sides{observed->baseline(), observed->candidate()};
        for (std::size_t side = 0; side < sides.size(); ++side) {
          pair.sides[side].reserve(sides[side]->size());
          for (const auto* observation : *sides[side]) {
            if (!ReadObservation(*observation, pair.sides[side].emplace_back())) {
              return false;
            }
          }
        }
      }
    }
    result = std::move(received);
    return true;
  }

  void WriteBuildStudyResult(
    const std::filesystem::path& path,
    const BuildStudyResult& result
  )
  {
    flatbuffers::FlatBufferBuilder buffer;
    const auto cases = WriteStudyRows<record::BuildCaseResult>(buffer, result.cases, [&](const auto& buildCase) {
      const auto pairs = WriteStudyRows<record::BuildPairObservation>(buffer, buildCase.pairs, [&](const auto& pair) {
        const auto side = [&](const auto& observations) {
          return WriteStudyRows<record::BuildObservation>(buffer, observations, [&](const auto& observation) {
            return WriteObservation(buffer, observation);
          });
        };
        return record::CreateBuildPairObservation(
          buffer,
          pair.candidateFirst,
          buffer.CreateString(pair.fault),
          side(pair.sides[0]),
          side(pair.sides[1]),
          buffer.CreateVectorOfStrings(pair.packageDifferences)
        );
      });
      return record::CreateBuildCaseResult(buffer, buffer.CreateString(buildCase.fault), pairs);
    });
    std::vector<std::uint8_t> completed;
    completed.reserve(result.completedCases.size());
    for (const auto kind : result.completedCases) {
      completed.push_back(static_cast<std::uint8_t>(kind));
    }
    buffer.FinishSizePrefixed(
      record::CreateBuildStudyReceipt(
        buffer,
        BuildStudyRecordVersion,
        buffer.CreateString(result.question),
        buffer.CreateString(result.experiment),
        buffer.CreateString(result.machine),
        buffer.CreateString(result.machineDescription),
        buffer.CreateString(result.form),
        buffer.CreateString(result.revisions[0]),
        buffer.CreateString(result.revisions[1]),
        buffer.CreateString(result.plans[0]),
        buffer.CreateString(result.plans[1]),
        result.expectedPairs,
        result.expectedMachines,
        result.packageBuild,
        cases,
        result.finished,
        buffer.CreateVector(completed),
        result.requiresReadEvidence,
        result.control
      ),
      BuildStudyRecordIdentifier
    );
    PublishBuildRecord(path, buffer);
  }

  void WriteBuildStudySchedule(
    const std::filesystem::path& file,
    const BuildStudyResult& result,
    const BuildStudySchedule& schedule
  )
  {
    flatbuffers::FlatBufferBuilder buffer;
    const auto cases = WriteStudyRows<record::BuildCaseSchedule>(buffer, schedule.cases, [&](const auto& row) {
      return record::CreateBuildCaseSchedule(
        buffer, static_cast<std::uint8_t>(row.kind), buffer.CreateVector(row.candidateFirst)
      );
    });
    buffer.FinishSizePrefixed(
      record::CreateBuildStudySchedule(
        buffer,
        BuildStudyRecordVersion,
        buffer.CreateString(result.experiment),
        buffer.CreateString(result.machine),
        buffer.CreateString(result.form),
        buffer.CreateString(result.revisions[0]),
        buffer.CreateString(result.revisions[1]),
        result.expectedMachines,
        schedule.observationsPerSide,
        result.packageBuild,
        cases,
        result.requiresReadEvidence,
        result.control
      ),
      BuildScheduleIdentifier
    );
    PublishBuildRecord(file, buffer);
  }

  bool ReadBuildStudySchedule(
    std::istream& input,
    const BuildStudyResult& result,
    BuildStudySchedule& schedule
  )
  {
    const auto bytes = ReadVerifiedBuildRecord<record::BuildStudySchedule>(input, BuildScheduleIdentifier);
    if (bytes.empty()) {
      return false;
    }
    const auto& record = *flatbuffers::GetSizePrefixedRoot<record::BuildStudySchedule>(bytes.data());
    if (
      record.version() != BuildStudyRecordVersion || record.experiment()->string_view() != result.experiment ||
      record.machine()->string_view() != result.machine || record.form()->string_view() != result.form ||
      record.baseline_revision()->string_view() != result.revisions[0] ||
      record.candidate_revision()->string_view() != result.revisions[1] ||
      record.machines() != result.expectedMachines || record.package_build() != result.packageBuild ||
      record.requires_read_evidence() != result.requiresReadEvidence || record.control() != result.control ||
      record.observations_per_side() == 0 || record.cases()->size() == 0 ||
      record.cases()->size() > (result.packageBuild ? 1 : result.cases.size())
    ) {
      return false;
    }
    BuildStudySchedule received;
    received.observationsPerSide = record.observations_per_side();
    received.cases.reserve(record.cases()->size());
    std::array<bool, BuildCaseNames.size()> seen{};
    for (const auto* row : *record.cases()) {
      const auto index = row->case_index();
      const auto& order = *row->candidate_first();
      if (
        index >= seen.size() || seen[index] || order.size() != result.expectedPairs ||
        (result.packageBuild && index != static_cast<std::uint8_t>(BuildCase::Uncached)) ||
        std::ranges::any_of(
          order,
          [](std::uint8_t side) {
        return side > 1;
      }
        ) ||
        (!result.packageBuild && std::ranges::count(order, std::uint8_t{1}) != order.size() / 2)
      ) {
        return false;
      }
      seen[index] = true;
      received.cases.push_back({static_cast<BuildCase>(index), {order.begin(), order.end()}});
    }
    schedule = std::move(received);
    return true;
  }
} // namespace benchmark_report
