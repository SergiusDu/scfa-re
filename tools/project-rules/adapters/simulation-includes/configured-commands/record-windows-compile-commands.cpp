// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Holds the compile commands of the simulation objects of Windows against the list of sources that own them.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
#include "configured-commands.h"

#include <map>
#include <set>
#include <stdexcept>

namespace scfa::simulation_includes
{
  std::vector<RecordedCommand> WindowsCommands(
    const fs::path& build,
    const fs::path& sourcesRoot,
    const fs::path& owner,
    const fs::path& sourceList,
    const fs::path& objectList,
    const std::span<const NinjaCompileCommand> commands
  )
  {
    const std::set<std::string_view> extensions{".c", ".cc", ".cpp", ".cxx", ".c++", ".cp", ".s", ".asm"};
    std::set<fs::path> sources;
    for (const auto& entry : Lines(ReadFile(sourceList))) {
      if (!entry.empty() && extensions.contains(LowerAscii(ToUtf8(FromUtf8(entry).extension())))) {
        sources.insert(PathKey(Resolve(sourcesRoot, entry)));
      }
    }
    std::set<fs::path> objects;
    for (const auto& entry : Lines(ReadFile(objectList))) {
      const auto object = Resolve(build, entry);
      if (!IsBelow(owner, object) || LowerAscii(ToUtf8(object.extension())) != ".obj") {
        throw std::runtime_error("Windows simulation objects must belong to the configured engine target");
      }
      if (!objects.insert(PathKey(object)).second) {
        throw std::runtime_error("duplicate configured Windows simulation object: " + ToUtf8(object));
      }
    }
    if (sources.empty() || objects.empty()) {
      throw std::runtime_error("Windows simulation source or object list is empty");
    }

    // The header is no object that a program links, so the list may leave it out. What it has read counts all the same.
    constexpr std::string_view header = "cmake_pch.hxx.pch";
    const auto headerObject = PathKey(owner / header);
    const auto headerSource = PathKey(owner / "cmake_pch.hxx.cxx");
    bool usesHeader = false;
    const auto buildKey = PathKey(build);
    std::set<fs::path> seenObjects;
    std::set<fs::path> seenSources;
    std::map<std::string, RecordedCommand> rows;
    for (const auto& row : commands) {
      const auto directory = FromUtf8(row.directory);
      const auto output = Resolve(directory, row.output);
      const auto outputKey = PathKey(output);
      const bool precompiled = outputKey == headerObject;
      if (!precompiled && !objects.contains(outputKey)) {
        continue;
      }
      const auto source = Resolve(directory, row.file);
      const auto sourceKey = PathKey(source);
      if (
        !directory.is_absolute() || PathKey(fs::weakly_canonical(directory)) != buildKey ||
        !seenObjects.insert(outputKey).second || !seenSources.insert(sourceKey).second
      ) {
        throw std::runtime_error(
          "ambiguous Windows simulation evidence for " + ToUtf8(source) + " and " + ToUtf8(output)
        );
      }
      if (precompiled && sourceKey != headerSource) {
        throw std::runtime_error("unexpected source for the Windows simulation precompiled header: " + ToUtf8(source));
      }
      if (!precompiled && !sources.contains(sourceKey)) {
        throw std::runtime_error(
          "Windows simulation object has a source outside the configured partition: " + ToUtf8(source)
        );
      }
      usesHeader |= !precompiled && row.command.contains(header);
      if (LowerAscii(ToUtf8(source.extension())) == ".asm") {
        continue;
      }
      const auto outputName = ToUtf8(output);
      rows.emplace(
        outputName,
        RecordedCommand{
          .source = ToUtf8(source), .output = outputName, .directory = ToUtf8(build), .precompiled = precompiled
        }
      );
    }
    if (usesHeader && !seenObjects.contains(headerObject)) {
      throw std::runtime_error("the Windows simulation has no compiler command for its precompiled header");
    }
    for (const auto& object : objects) {
      if (!seenObjects.contains(object)) {
        throw std::runtime_error("Windows simulation object lacks a configured compiler command: " + ToUtf8(object));
      }
    }
    for (const auto& source : sources) {
      if (!seenSources.contains(source)) {
        throw std::runtime_error("Windows simulation source lacks a selected object: " + ToUtf8(source));
      }
    }
    if (rows.empty()) {
      throw std::runtime_error("Windows simulation has no configured C or C++ objects");
    }
    std::vector<RecordedCommand> result;
    result.reserve(rows.size());
    for (auto& [output, row] : rows) {
      result.push_back(std::move(row));
    }
    return result;
  }
} // namespace scfa::simulation_includes
