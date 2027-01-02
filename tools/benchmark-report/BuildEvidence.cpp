// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#the-build-as-the-work
#include "BuildEvidence.h"
#include "FilesRead.h"

#include <algorithm>
#include <charconv>
#include <format>
#include <numeric>
#include <ranges>
#include <set>
#include <stdexcept>
#include <unordered_set>

namespace benchmark_report
{
  namespace
  {
    std::uint64_t Number(
      std::string_view text,
      int base = 10
    )
    {
      std::uint64_t value = 0;
      const auto parsed = std::from_chars(text.data(), text.data() + text.size(), value, base);
      if (parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size()) {
        throw std::runtime_error(std::format("invalid evidence counter {:?}", text));
      }
      return value;
    }

    std::string_view Take(
      std::string_view& text,
      char delimiter
    )
    {
      const auto end = text.find(delimiter);
      if (end == std::string_view::npos) {
        throw std::runtime_error("truncated evidence record");
      }
      const auto field = text.substr(0, end);
      text.remove_prefix(end + 1);
      return field;
    }

    constexpr std::array<std::string_view, 53> CacheFields{
      "autoconf_test",
      "bad_compiler_arguments",
      "bad_input_file",
      "bad_output_file",
      "cache_miss",
      "cache_size_kibibyte",
      "called_for_link",
      "called_for_preprocessing",
      "cleanups_performed",
      "compile_failed",
      "compiler_check_failed",
      "compiler_produced_empty_output",
      "compiler_produced_no_output",
      "compiler_produced_stdout",
      "could_not_find_compiler",
      "could_not_use_modules",
      "could_not_use_precompiled_header",
      "direct_cache_hit",
      "direct_cache_miss",
      "disabled",
      "error_hashing_extra_file",
      "files_in_cache",
      "internal_error",
      "local_storage_hit",
      "local_storage_miss",
      "local_storage_read_hit",
      "local_storage_read_miss",
      "local_storage_write",
      "max_cache_size_kibibyte",
      "max_files_in_cache",
      "missing_cache_file",
      "modified_input_file",
      "multiple_source_files",
      "no_input_file",
      "output_to_stdout",
      "preprocessed_cache_hit",
      "preprocessed_cache_miss",
      "preprocessor_error",
      "recache",
      "remote_storage_error",
      "remote_storage_hit",
      "remote_storage_miss",
      "remote_storage_read_hit",
      "remote_storage_read_miss",
      "remote_storage_timeout",
      "remote_storage_write",
      "stats_updated_timestamp",
      "stats_zeroed_timestamp",
      "unsupported_code_directive",
      "unsupported_compiler_option",
      "unsupported_environment_variable",
      "unsupported_source_encoding",
      "unsupported_source_language"
    };
  } // namespace

  bool IsNinjaCompile(
    const ProgramCommands::Command& step
  )
  {
    return step.ninjaRule.contains("_COMPILER_");
  }

  std::vector<BuildStep> ReadNinjaAppend(
    std::string_view before,
    std::string_view after,
    const bool windows
  )
  {
    if (after.empty() && before.empty()) {
      return {};
    }
    if ((!before.empty() && !before.ends_with('\n')) || !after.starts_with(before)) {
      throw std::runtime_error("Ninja rewrote its build log during the observation");
    }
    // Ninja's build log is a tab-delimited format. Both supported versions record start/end in milliseconds.
    const auto version = Take(after, '\n');
    if (version != "# ninja log v6" && version != "# ninja log v7") {
      throw std::runtime_error(std::format("unknown Ninja log version {:?}", version));
    }
    if (!before.empty()) {
      after.remove_prefix(before.size() - version.size() - 1);
    }
    std::vector<BuildStep> steps;
    while (!after.empty()) {
      auto row = Take(after, '\n');
      const auto start = Number(Take(row, '\t'));
      const auto end = Number(Take(row, '\t'));
      const auto timestamp = Take(row, '\t');
      std::int64_t mtime = 0;
      const auto timestampRead = std::from_chars(timestamp.data(), timestamp.data() + timestamp.size(), mtime);
      const auto output = Take(row, '\t');
      const auto hash = Number(row, 16);
      if (
        output.empty() || end < start || timestampRead.ec != std::errc{} ||
        timestampRead.ptr != timestamp.data() + timestamp.size()
      ) {
        throw std::runtime_error("invalid Ninja log output or interval");
      }
      auto& step = steps.emplace_back(std::string(output), std::string(), start, end, mtime, hash);
      if (windows) { // the plan names its files with a slash
        std::ranges::replace(step.output, '\\', '/');
      }
    }
    return steps;
  }

  CacheSnapshot ReadCacheSnapshot(
    std::string_view stats
  )
  {
    static constexpr std::array uncacheable{
      "autoconf_test",
      "bad_compiler_arguments",
      "bad_input_file",
      "bad_output_file",
      "called_for_link",
      "called_for_preprocessing",
      "compile_failed",
      "compiler_check_failed",
      "compiler_produced_empty_output",
      "compiler_produced_no_output",
      "compiler_produced_stdout",
      "could_not_find_compiler",
      "could_not_use_modules",
      "could_not_use_precompiled_header",
      "disabled",
      "error_hashing_extra_file",
      "internal_error",
      "missing_cache_file",
      "modified_input_file",
      "multiple_source_files",
      "no_input_file",
      "output_to_stdout",
      "preprocessor_error",
      "unsupported_code_directive",
      "unsupported_compiler_option",
      "unsupported_environment_variable",
      "unsupported_source_encoding",
      "unsupported_source_language"
    };
    CacheSnapshot snapshot;
    std::set<std::string_view> fields;
    while (!stats.empty()) {
      auto row = Take(stats, '\n');
      const auto field = Take(row, '\t');
      if (!std::ranges::binary_search(CacheFields, field)) {
        throw std::runtime_error(std::format("unknown ccache counter {:?}", field));
      }
      const auto value = Number(row);
      if (!fields.insert(field).second) {
        throw std::runtime_error(std::format("duplicate ccache counter {}", field));
      }
      if (field == "direct_cache_hit" || field == "preprocessed_cache_hit") {
        snapshot.counts.hit += value;
      } else if (field == "cache_miss") {
        snapshot.counts.miss = value;
      } else if (field == "files_in_cache") {
        snapshot.files = value;
      } else if (std::ranges::find(uncacheable, field) != uncacheable.end()) {
        snapshot.counts.uncacheable += value;
      }
    }
    for (const auto key : {"direct_cache_hit", "preprocessed_cache_hit", "cache_miss", "files_in_cache"}) {
      if (!fields.contains(key)) {
        throw std::runtime_error(std::format("ccache --print-stats omitted {}", key));
      }
    }
    return snapshot;
  }

  CacheCounts SubtractCacheCounts(
    const CacheSnapshot& before,
    const CacheSnapshot& after
  )
  {
    const auto delta = [](std::uint64_t oldCount, std::uint64_t newCount) {
      if (newCount < oldCount) {
        throw std::runtime_error("ccache reset counters during the observation");
      }
      return newCount - oldCount;
    };
    return {
      delta(before.counts.hit, after.counts.hit),
      delta(before.counts.miss, after.counts.miss),
      delta(before.counts.uncacheable, after.counts.uncacheable)
    };
  }

  std::vector<std::string> ReadCacheMissFiles(
    std::string_view before,
    std::string_view after,
    const SideFolders& folders,
    std::vector<std::string>* hits
  )
  {
    if (!after.starts_with(before) || (!before.empty() && !before.ends_with('\n'))) {
      throw std::runtime_error("ccache rewrote its statistics log during the observation");
    }
    after.remove_prefix(before.size());
    std::string source;
    std::vector<std::string> misses;
    while (!after.empty()) {
      auto row = Take(after, '\n');
      if (row.starts_with("# ")) {
        source = row.substr(2);
        if (!std::filesystem::path(source).is_absolute()) {
          source = (std::filesystem::path(folders.build) / source).lexically_normal().string();
        }
        Shorten(source, folders, false);
      } else if (!std::ranges::binary_search(CacheFields, row)) {
        throw std::runtime_error(std::format("unknown ccache statistics log row {:?}", row));
      } else if (row == "cache_miss") {
        if (source.empty()) {
          throw std::runtime_error("ccache statistics recorded a miss with no source");
        }
        misses.push_back(source);
      } else if (hits != nullptr && (row == "direct_cache_hit" || row == "preprocessed_cache_hit")) {
        if (source.empty()) {
          throw std::runtime_error("ccache statistics recorded a hit with no source");
        }
        hits->push_back(source);
      }
    }
    return misses;
  }

  void ReadBuildHeaderUsers(
    BuildPlan& plan,
    std::span<const NinjaDependencyRecord> dependencies,
    const SideFolders& folders,
    bool windows
  )
  {
    for (const auto& row : dependencies) {
      if (!row.valid) {
        continue;
      }
      const auto output = OutputName(row.output);
      for (const auto input : row.inputs) {
        std::string header(input);
        Shorten(header, folders, windows);
        if (header.starts_with("<checkout>/")) {
          plan.headerUsers[header].push_back(output);
        }
      }
    }
  }

  void IndexBuildPlan(
    BuildPlan& plan,
    const BuildPlan* indexedRecipe
  )
  {
    const auto& commands = plan.commands.commands;
    if (
      indexedRecipe != nullptr &&
      std::ranges::equal(commands, indexedRecipe->commands.commands, [](const auto& one, const auto& other) {
      return one.output == other.output && one.others == other.others && one.madeOf == other.madeOf;
    })
    ) {
      plan.dependencyIndex = indexedRecipe->dependencyIndex;
      return;
    }
    auto index = std::make_shared<BuildDependencyIndex>();
    index->outputIndex.reserve(commands.size());
    for (std::size_t at = 0; at < commands.size(); ++at) {
      const auto add = [&](const std::string& output) {
        if (!index->outputIndex.emplace(output, at).second) {
          throw std::runtime_error("Ninja plan repeats output " + output);
        }
      };
      add(commands[at].output);
      for (const auto& output : commands[at].others) {
        add(output);
      }
    }
    index->successorOffsets.resize(commands.size() + 1);
    std::vector<std::size_t> incoming(commands.size());
    std::vector<std::pair<std::size_t, std::size_t>> edges;
    for (std::size_t at = 0; at < commands.size(); ++at) {
      for (const auto& input : commands[at].madeOf) {
        const auto maker = index->outputIndex.find(input);
        if (maker != index->outputIndex.end() && maker->second != at) {
          edges.emplace_back(maker->second, at);
          ++index->successorOffsets[maker->second + 1];
          ++incoming[at];
        }
      }
    }
    std::inclusive_scan(
      index->successorOffsets.begin(), index->successorOffsets.end(), index->successorOffsets.begin()
    );
    auto nextSuccessor = index->successorOffsets;
    index->successors.resize(edges.size());
    for (const auto& [maker, user] : edges) {
      index->successors[nextSuccessor[maker]++] = user;
    }
    auto& order = index->dependencyOrder;
    order.reserve(commands.size());
    for (std::size_t at = 0; at < commands.size(); ++at) {
      if (incoming[at] == 0) {
        order.push_back(at);
      }
    }
    for (std::size_t read = 0; read < order.size(); ++read) {
      for (const auto next : index->Successors(order[read])) {
        if (--incoming[next] == 0) {
          order.push_back(next);
        }
      }
    }
    if (order.size() != commands.size()) {
      throw std::runtime_error("Ninja plan is cyclic");
    }
    plan.dependencyIndex = std::move(index);
  }

  bool RunsInEachNinjaPhase(
    const BuildPlan& plan,
    const std::string_view output
  )
  {
    return (plan.commands.startsInstrumentation && output == "start_instrument") ||
      output == "CMakeFiles/cmake.verify_globs" || output.ends_with("/CMakeFiles/cmake.verify_globs");
  }

  bool CacheNamesProgram(
    const std::string_view field,
    const std::string_view value
  )
  {
    constexpr std::array fields{
      "CMAKE_AR",
      "CMAKE_RANLIB",
      "CMAKE_NM",
      "CMAKE_LINKER",
      "CMAKE_MT",
      "CMAKE_OBJDUMP",
      "CMAKE_OBJCOPY",
      "CMAKE_DLLTOOL",
      "CMAKE_STRIP",
      "CMAKE_TAPI",
      "CMAKE_INSTALL_NAME_TOOL",
      "CMAKE_MAKE_PROGRAM",
      "CMAKE_CTEST_COMMAND",
      "CMAKE_COMMAND",
      "SCFA_GIT",
      "SCFA_CCACHE"
    };
    const bool names = std::ranges::contains(fields, field) ||
      (field.starts_with("CMAKE_") &&
       (field.ends_with("_COMPILER") || field.ends_with("_COMPILER_AR") || field.ends_with("_COMPILER_RANLIB")));
    // CMakeFindBinUtils.cmake writes ":" as "noop for ranlib": Microsoft's archiver makes the index itself.
    const bool noRanlib = field == "CMAKE_RANLIB" && value == ":";
    return names && !noRanlib && !value.empty() && !value.ends_with("-NOTFOUND");
  }

  void KeepPreparedCommandHashes(
    BuildPlan& plan,
    const std::span<const BuildStep> steps
  )
  {
    for (const auto& step : steps) {
      const auto [known, first] = plan.commandHashes.emplace(step.output, step.commandHash);
      if (!first && (!RunsInEachNinjaPhase(plan, step.output) || known->second != step.commandHash)) {
        throw std::runtime_error("repeated Ninja preparation record for " + step.output);
      }
    }
  }

  void ValidateBuildObservation(
    BuildCase kind,
    const BuildPlan& plan,
    std::string_view change,
    bool cacheWasEmpty,
    BuildObservation& observation,
    std::span<const std::string> hitSources
  )
  {
    const auto& commands = plan.commands.commands;
    const auto& index = *plan.dependencyIndex;
    const auto conditions = BuildCaseConditions.at(static_cast<unsigned>(kind));
    std::vector<bool> allowed(commands.size(), conditions.allCommands);
    std::vector<bool> required(commands.size(), false);
    std::vector<bool> downstream(commands.size());
    const auto header = plan.headerUsers.find(change);
    for (std::size_t at = 0; at < commands.size(); ++at) {
      const auto& step = commands[at];
      required[at] = (kind == BuildCase::Source && IsNinjaCompile(step) && step.source == change) ||
        (kind == BuildCase::Header && IsNinjaCompile(step) && header != plan.headerUsers.end() &&
         std::ranges::find(header->second, step.output) != header->second.end()) ||
        (kind == BuildCase::Link && std::ranges::find(plan.products, step.output) != plan.products.end());
      allowed[at] = allowed[at] || required[at] || RunsInEachNinjaPhase(plan, step.output);
      downstream[at] = required[at] && (kind == BuildCase::Source || kind == BuildCase::Header);
    }
    std::vector<std::uint64_t> elapsed(commands.size());
    std::vector<bool> ran(commands.size());
    std::vector<const BuildStep*> actions(commands.size());
    std::unordered_set<std::string_view> outputs;
    outputs.reserve(observation.steps.size());
    for (auto& step : observation.steps) {
      const bool again = !outputs.insert(step.output).second;
      if (again && !RunsInEachNinjaPhase(plan, step.output)) {
        throw BuildCaseStateMismatch("repeated Ninja observation for " + step.output);
      }
      const auto hash = plan.commandHashes.find(step.output);
      if (hash == plan.commandHashes.end()) {
        throw BuildCaseStateMismatch("no expected Ninja command identity for " + step.output);
      }
      if (hash->second != step.commandHash) {
        throw BuildCaseStateMismatch("Ninja command changed for " + step.output);
      }
      auto found = index.outputIndex.find(step.output);
      if (
        found == index.outputIndex.end() && !plan.binaryPrefix.empty() && step.output.starts_with(plan.binaryPrefix)
      ) {
        found = index.outputIndex.find(step.output.substr(plan.binaryPrefix.size()));
      }
      if (found == index.outputIndex.end()) {
        if (RunsInEachNinjaPhase(plan, step.output)) { // no target of ours depends on it, so the plan does not name it
          step.kind = step.output == "start_instrument" ? "instrumentation" : "glob check";
          continue;
        }
        throw BuildCaseStateMismatch("unexpected Ninja step: " + step.output);
      }
      const auto at = found->second;
      const auto& command = commands[at];
      const auto* previous = actions[at];
      if (
        previous && !again &&
        (previous->start != step.start || previous->end != step.end || previous->commandHash != step.commandHash)
      ) {
        throw BuildCaseStateMismatch("Ninja outputs disagree on the observation of " + command.output);
      }
      actions[at] = &step;
      step.kind = RunsInEachNinjaPhase(plan, step.output)                        ? "glob check"
        : command.output != step.output                                   ? "build step"
        : IsNinjaCompile(command)                                                 ? "compile"
        : std::ranges::find(plan.products, command.output) != plan.products.end() ? "link"
                                                                                  : "build step";
      ran[at] = true;
      elapsed[at] = (again ? elapsed[at] : 0) + step.end - step.start;
    }
    std::vector<std::uint64_t> chain(commands.size());
    std::vector<std::size_t> previous(commands.size(), commands.size());
    std::size_t longestAt = commands.size();
    bool linked = false;
    for (const auto at : index.dependencyOrder) {
      const bool product = std::ranges::find(plan.products, commands[at].output) != plan.products.end();
      linked = linked || (downstream[at] && product);
      if (ran[at] && !(allowed[at] || downstream[at])) {
        throw BuildCaseStateMismatch("unexpected step for the case: " + commands[at].output);
      }
      // Ninja looks at its own plan first and makes it anew only when a file of the project's build has changed. The plan
      // was made and judged before, so here this one step has to rest.
      const bool remakesThePlan = commands[at].output == "build.ninja";
      if (remakesThePlan && ran[at]) {
        throw BuildCaseStateMismatch("the plan was made anew while the build was measured");
      }
      if ((required[at] || conditions.allCommands || (downstream[at] && product)) && !remakesThePlan && !ran[at]) {
        throw BuildCaseStateMismatch("missing expected step: " + commands[at].output);
      }
      chain[at] += elapsed[at];
      if (ran[at] && (longestAt == commands.size() || chain[at] > observation.longest)) {
        observation.longest = chain[at];
        longestAt = at;
      }
      for (const auto next : index.Successors(at)) {
        downstream[next] = downstream[next] || downstream[at];
        if (chain[next] < chain[at]) {
          chain[next] = chain[at];
          previous[next] = at;
        }
      }
    }
    for (std::size_t at = longestAt; at != commands.size(); at = previous[at]) {
      if (ran[at]) {
        observation.longestChain.push_back(commands[at].output);
      }
    }
    std::ranges::reverse(observation.longestChain);
    if ((kind == BuildCase::Source || kind == BuildCase::Header) && !linked) {
      throw BuildCaseStateMismatch("the edited input has no product link in the plan");
    }
    if (
      (kind == BuildCase::Source || kind == BuildCase::Header || kind == BuildCase::Link) &&
      std::ranges::none_of(required, [](bool one) {
      return one;
    })
    ) {
      throw std::runtime_error("the chosen change has no step in the build plan");
    }
    const auto count = [&] {
      return static_cast<std::uint64_t>(std::ranges::count_if(index.dependencyOrder, [&](std::size_t at) {
        return ran[at] && IsNinjaCompile(commands[at]);
      }));
    };
    const auto& cache = observation.cache;
    if (!conditions.usesCache && (cache.hit != 0 || cache.miss != 0 || cache.uncacheable != 0)) {
      throw BuildCaseStateMismatch("cache activity in a case without compilation");
    }
    if (kind == BuildCase::Empty || kind == BuildCase::Full) {
      std::map<std::string_view, std::size_t> compiled;
      for (const auto& step : commands) {
        if (IsNinjaCompile(step)) {
          ++compiled[step.source];
        }
      }
      const auto verify = [&](const auto& sources) {
        for (const auto& source : sources) {
          const auto known = compiled.find(source);
          if (known == compiled.end() || known->second == 0) {
            throw BuildCaseStateMismatch("ccache record has no corresponding compilation: " + source);
          }
          --known->second;
        }
      };
      if (!plan.cache.empty() && (hitSources.size() != cache.hit || observation.cacheMissFiles.size() != cache.miss)) {
        throw BuildCaseStateMismatch("ccache counters and per-source records disagree");
      }
      verify(hitSources);
      verify(observation.cacheMissFiles);
    }
    if (
      kind == BuildCase::Empty &&
      (!cacheWasEmpty || cache.hit != 0 || cache.miss == 0 || cache.miss + cache.uncacheable != count())
    ) {
      throw BuildCaseStateMismatch("empty cache: expected an empty store and misses for the compilation");
    }
    if (
      kind == BuildCase::Full && (cache.hit == 0 || cache.hit != count() || cache.miss != 0 || cache.uncacheable != 0)
    ) {
      throw BuildCaseStateMismatch("full cache: an object was made anew");
    }
  }

  bool HasBuildSnapshotSpace(
    std::uintmax_t free,
    std::uintmax_t tree,
    unsigned copies
  )
  {
    return copies != 0 && tree <= free / copies;
  }
} // namespace benchmark_report
