// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Refuses a simulation object whose compiler has read a file from a folder that is closed to the simulation.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
#include "check-compiled-files.h"

#include "../configured-commands/recorded-compile-commands.h"
#include "ninja-dependency-log.h"
#include "simulation-file-readers.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <limits>
#include <map>
#include <set>
#include <stdexcept>
#include <thread>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace scfa::simulation_includes
{
  namespace
  {
    struct Object
    {
      fs::path source;
      fs::path output;
      bool precompiled;
    };

    std::map<fs::path, Object> ReadObjects(
      const fs::path& commands,
      const fs::path& build
    )
    {
      const auto rows = ReadCompileCommandsRecord(ReadFile(commands));
      const auto buildIdentity = PathKey(build);
      auto knownDirectory = build;
      std::map<fs::path, Object> objects;
      for (const auto& row : rows) {
        auto source = FromUtf8(row.source);
        auto output = FromUtf8(row.output);
        const auto directory = FromUtf8(row.directory);
        if (!source.is_absolute() || !output.is_absolute() || !directory.is_absolute()) {
          throw std::runtime_error("invalid configured simulation command for " + ToUtf8(source));
        }
        if (directory != knownDirectory) {
          if (PathKey(fs::weakly_canonical(directory)) != buildIdentity) {
            throw std::runtime_error(
              "configured simulation command for " + ToUtf8(source) +
              " uses a different build directory: " + ToUtf8(directory)
            );
          }
          knownDirectory = directory;
        }
        auto realOutput = fs::weakly_canonical(output);
        const auto identity = PathKey(realOutput);
        if (!HasPrefix(buildIdentity, identity) || identity == buildIdentity) {
          throw std::runtime_error("simulation output outside the configured build: " + ToUtf8(output));
        }
        if (!objects.emplace(identity, Object{std::move(source), std::move(realOutput), row.precompiled}).second) {
          throw std::runtime_error("duplicate configured simulation output: " + ToUtf8(output));
        }
      }
      return objects;
    }

    constexpr std::uint64_t WindowsNinjaTimestamp(
      const std::uint32_t high,
      const std::uint32_t low
    ) noexcept
    {
      // Ninja subtracts its epoch from the raw FILETIME in 100 ns ticks.
      // https://github.com/ninja-build/ninja/blob/v1.13.2/src/disk_interface.cc#L63-L69
      constexpr std::uint64_t ninjaFiletimeEpoch = 12'622'770'400ULL * 10'000'000;
      return ((static_cast<std::uint64_t>(high) << 32) | low) - ninjaFiletimeEpoch;
    }

    static_assert(WindowsNinjaTimestamp(0x01DD'A4C6, 0x6B46'5687) == 8'217'032'001'234'567);

    std::uint64_t NinjaTimestamp(
      const fs::path& path
    )
    {
#if defined(_WIN32)
      WIN32_FILE_ATTRIBUTE_DATA attributes;
      if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &attributes)) {
        const auto error = GetLastError();
        throw std::runtime_error(
          "cannot read Windows timestamp for compiler output " + ToUtf8(path) + " (Win32 error " +
          std::to_string(error) + ")"
        );
      }
      const auto& fileTime = attributes.ftLastWriteTime;
      return WindowsNinjaTimestamp(fileTime.dwHighDateTime, fileTime.dwLowDateTime);
#else
      const auto fileTime = fs::last_write_time(path);
      const auto unixTime = decltype(fileTime)::clock::to_sys(fileTime).time_since_epoch();
      return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(unixTime).count());
#endif
    }

    constexpr std::uint32_t kNone = std::numeric_limits<std::uint32_t>::max();

    /** The files that the compiler has read, each by a small number: some thousand objects read the same headers. */
    struct ReadFiles
    {
      std::vector<std::uint32_t> ofNode; ///< the number of the file of each path in the log, or kNone
      std::map<fs::path, std::uint32_t> numbers;
      std::vector<const fs::path*> paths;
      std::vector<bool> closed;
      std::vector<std::uint32_t> seenBy; ///< the last object that has read the file, as one names a file more than once
    };

    /** The path of <node> is followed once, and once is asked whether the file is closed. */
    std::uint32_t FileOf(
      ReadFiles& files,
      const std::vector<NinjaNode>& nodes,
      const std::uint32_t node,
      const CompiledFilesQuestion& question
    )
    {
      auto& number = files.ofNode[node];
      if (number == kNone) {
        const auto key = PathKey(fs::weakly_canonical(question.build / FromUtf8(nodes[node].path)));
        const auto [found, added] = files.numbers.try_emplace(key, static_cast<std::uint32_t>(files.paths.size()));
        if (added) {
          files.paths.push_back(&found->first);
          files.seenBy.push_back(kNone);
          files.closed.push_back(std::ranges::any_of(question.closed, [&](const fs::path& folder) {
            return HasPrefix(folder, key);
          }));
        }
        number = found->second;
      }
      return number;
    }

    /** Moves the readers of each file into <graph>, which has the objects already. */
    std::string GraphRecord(
      SimulationFileReaders graph,
      std::vector<std::vector<std::uint32_t>> readers, ///< by the number of the file
      const ReadFiles& files
    )
    {
      for (const auto& [path, number] : files.numbers) {
        if (number < readers.size() && !readers[number].empty()) {
          graph.files.push_back({ToUtf8(path), std::move(readers[number])});
        }
      }
      return SimulationFileReadersRecord(graph);
    }

    CompiledFilesCount CheckObjects(
      const std::string_view log,
      const CompiledFilesQuestion& question,
      const std::map<fs::path, Object>& objects
    )
    {
      const auto nodes = ReadNinjaLog(log);
      std::map<fs::path, const NinjaNode*> outputs;
      for (const auto& node : nodes) {
        if (!node.hasDependencies) {
          continue;
        }
        auto key = PathKey(fs::weakly_canonical(question.build / FromUtf8(node.path)));
        if (objects.contains(key) && !outputs.emplace(key, &node).second) {
          throw std::runtime_error("multiple Ninja object records resolve to " + ToUtf8(key));
        }
      }

      ReadFiles files;
      files.ofNode.assign(nodes.size(), kNone);
      SimulationFileReaders graph;
      std::vector<std::vector<std::uint32_t>> readers; // only for the graph, by the number of the file
      CompiledFilesCount count;
      std::uint32_t unit = 0;
      for (const auto& [key, object] : objects) {
        const auto output = outputs.find(key);
        const auto source = ToUtf8(object.source);
        if (output == outputs.end()) {
          throw std::runtime_error(source + ": missing compiler dependencies for " + ToUtf8(object.output));
        }
        const auto& node = *output->second;
        if (node.mtime == 0 || node.mtime != NinjaTimestamp(object.output)) {
          throw std::runtime_error(source + ": stale compiler dependencies for " + ToUtf8(object.output));
        }
        const auto sourceKey = PathKey(fs::weakly_canonical(object.source));
        bool readsSource = false;
        std::uint32_t includes = 0;
        for (std::size_t offset = 0; offset < node.dependencyIds.size(); offset += kNinjaWordSize) {
          const auto file = FileOf(files, nodes, ReadNinjaWord(node.dependencyIds, offset), question);
          if (files.seenBy[file] == unit) {
            continue;
          }
          files.seenBy[file] = unit;
          if (!readsSource && *files.paths[file] == sourceKey) {
            readsSource = true;
            continue;
          }
          if (files.closed[file]) {
            throw std::runtime_error(source + " includes forbidden header " + ToUtf8(*files.paths[file]));
          }
          ++includes;
          if (!question.graph.empty()) {
            readers.resize(std::max(readers.size(), files.paths.size()));
            readers[file].push_back(unit);
          }
        }
        if (!readsSource) {
          throw std::runtime_error(source + ": compiler dependency evidence omits its configured source");
        }
        ++(object.precompiled ? count.precompiled : count.objects);
        if (!question.graph.empty()) {
          graph.objects.push_back({source, ToUtf8(object.output), object.precompiled, includes});
        }
        ++unit;
      }
      count.files = files.paths.size();
      if (!question.graph.empty()) {
        WriteWhole(question.graph, GraphRecord(std::move(graph), std::move(readers), files));
      }
      return count;
    }
  } // namespace

  CompiledFilesCount CheckCompiledFiles(
    const CompiledFilesQuestion& question
  )
  {
    const auto objects = ReadObjects(question.commands, question.build);
    for (unsigned attempt = 0;; ++attempt) {
      try {
        const auto log = ReadFile(question.build / ".ninja_deps");
        return CheckObjects(log, question, objects);
      } catch (const IncompleteNinjaLog&) { // Ninja is just writing it
        if (attempt == 3) {
          throw;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
      }
    }
  }
} // namespace scfa::simulation_includes
