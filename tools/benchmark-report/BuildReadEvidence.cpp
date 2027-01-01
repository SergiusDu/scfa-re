// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "BuildReadEvidence.h"

#include <algorithm>
#include <array>
#include <format>
#include <numeric>
#include <stdexcept>
#include <unordered_map>

namespace benchmark_report
{
  /** The <name> of a folder `built/<kind><name>-<release>-<digest>` on the way to <path>; empty when it has none. */
  static std::string NameInBuildCache(
    const std::string_view path,
    const std::string_view kind
  )
  {
    const auto folder = std::format("/built/{}", kind);
    const auto at = path.find(folder);
    if (at == path.npos) {
      return {};
    }
    auto name = path.substr(at + folder.size());
    name = name.substr(0, name.find('/'));
    for (int part = 0; part < 2; ++part) {
      const auto end = name.rfind('-');
      if (end == name.npos) {
        return {};
      }
      name = name.substr(0, end);
    }
    return std::string(name);
  }

  std::string NameOfReadFile(
    const std::filesystem::path& told,
    const std::filesystem::path& onDisk,
    const bool windows
  )
  {
    auto name = told.generic_string();
    if (!windows) {
      return name;
    }
    auto spelled = onDisk.generic_string();
    const auto small = [](const char letter) {
      return letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter - 'A' + 'a') : letter;
    };
    return std::ranges::equal(told.lexically_normal().generic_string(), spelled, {}, small, small) ? spelled : name;
  }

  BuildDifferenceLabel FileReadKind(
    const std::string_view path,
    const BuildReadSource source
  )
  {
    using enum BuildDifferenceKind;
    if (path.ends_with(".profdata")) {
      return {Profile, {}};
    }
    if (const auto at = path.find("/dependencies/"); at != path.npos) {
      const auto component = path.substr(at + std::string_view("/dependencies/").size());
      return {Dependencies, std::string(component.substr(0, component.find('/')))};
    }
    // What the build unpacked or made in the folder that all checkouts share: cmake/cache, `built/<kind>-<name>-<release>-<digest>`.
    if (const auto name = NameInBuildCache(path, "source-"); !name.empty()) {
      return {Dependencies, name};
    }
    if (path.contains("/built/dxc-")) {
      return {Dependencies, "dxc"};
    }
    if (source == BuildReadSource::Configure || path.starts_with("<build>/") || path.ends_with(".rsp")) {
      return {BuildFiles, {}};
    }
    if (path.starts_with("<checkout>/")) {
      return {Sources, {}};
    }
    if (path.contains(".sdk/") || path.contains("/Windows Kits/")) {
      return {Sdk, {}};
    }
    if (path.contains("/lib/clang/")) {
      return {Compiler, {}};
    }
    if (path.contains("/include/c++/") || path.contains("/VC/Tools/MSVC/") || path.contains("/cxx-library-")) {
      return {CxxLibrary, {}};
    }
    if (
      NameInBuildCache(path, "tool-") == "mingw-w64" || path.contains("/mingw-w64/") || path.contains("/mingw32/") || path.contains("/llvm-mingw-") ||
      path.contains("/x86_64-w64-mingw32/") || path.contains("/i686-w64-mingw32/")
    ) {
      return {CRuntime, {}};
    }
    if (
      path == "/usr/include" || path.starts_with("/usr/include/") || path.starts_with("/usr/lib/") ||
      path.starts_with("/lib/")
    ) {
      return {Sdk, {}};
    }
    throw std::runtime_error(std::format("{} has no comparison kind", path));
  }

  void AppendBuildEnvironmentReads(
    BuildReadEvidence& reads,
    const std::span<const std::string> environment
  )
  {
    for (const auto& variable : environment) {
      const auto delimiter = variable.find('=');
      if (delimiter == 0 || delimiter == std::string::npos) {
        throw std::runtime_error("build launcher supplied an invalid environment entry");
      }
      const auto name = variable.substr(0, delimiter);
      auto digest = DigestBuildValue(std::string_view(variable).substr(delimiter + 1));
      digest.path = "env:" + name;
      reads.entries.push_back(
        {std::move(digest),
         BuildDifferenceKind::Settings,
         name,
         static_cast<std::uint8_t>(BuildReadSource::Environment)}
      );
    }
    reads.complete |= static_cast<std::uint8_t>(BuildReadSource::Environment);
  }

  void SortBuildReadEntries(
    BuildReadEvidence& reads
  )
  {
    std::vector<std::size_t> sorted(reads.entries.size());
    std::iota(sorted.begin(), sorted.end(), 0);
    std::ranges::sort(sorted, {}, [&](std::size_t index) -> const auto& {
      return reads.entries[index].digest.path;
    });
    std::vector<std::size_t> position(sorted.size());
    std::vector<BuildReadEntry> entries;
    entries.reserve(sorted.size());
    for (const auto index : sorted) {
      position[index] = entries.size();
      entries.push_back(std::move(reads.entries[index]));
    }
    reads.entries = std::move(entries);
    for (auto& action : reads.actions) {
      for (auto& input : action.files) {
        input = position.at(input);
      }
      if (!action.ordered) {
        std::ranges::sort(action.files);
        const auto duplicates = std::ranges::unique(action.files);
        action.files.erase(duplicates.begin(), duplicates.end());
      }
    }
    std::ranges::sort(reads.actions, {}, &BuildActionReads::output);
  }

  static void RequireBuildReadEvidence(
    const BuildReadEvidence& reads,
    const std::string_view side
  )
  {
    constexpr std::array required{
      std::pair{BuildReadSource::Configure, "CMake configure inputs and cache tools"},
      std::pair{BuildReadSource::Compile, "Ninja object dependencies and response files"},
      std::pair{BuildReadSource::Link, "linker input lists"},
      std::pair{BuildReadSource::Program, "build executable digests"},
      std::pair{BuildReadSource::Environment, "build launcher environment"},
    };
    for (const auto& [source, description] : required) {
      if ((reads.complete & static_cast<std::uint8_t>(source)) == 0) {
        throw std::runtime_error(std::format("{} did not supply {}", side, description));
      }
    }
    std::string_view previous;
    for (const auto& row : reads.entries) {
      if (row.digest.path <= previous || row.sources == 0) {
        throw std::runtime_error(std::format("{} has malformed evidence for {}", side, row.digest.path));
      }
      if (!row.kind) {
        throw std::runtime_error(std::format("{} {} has no comparison kind", side, row.digest.path));
      }
      if (!row.digest.there) {
        throw std::runtime_error(std::format("{} {} has no file digest", side, row.digest.path));
      }
      previous = row.digest.path;
    }
    previous = {};
    for (const auto& action : reads.actions) {
      if (action.output <= previous || std::ranges::any_of(action.files, [&](auto index) {
        return index >= reads.entries.size();
      })) {
        throw std::runtime_error(std::format("{} has malformed action evidence for {}", side, action.output));
      }
      previous = action.output;
    }
  }

  std::vector<BuildInputDifference> CompareBuildReads(
    const BuildReadEvidence& baseline,
    const BuildReadEvidence& candidate
  )
  {
    RequireBuildReadEvidence(baseline, "baseline");
    RequireBuildReadEvidence(candidate, "candidate");
    std::vector<BuildInputDifference> differences;
    const auto note = [&](const BuildReadEntry& row, std::string_view change) {
      differences.push_back(
        {std::format("{} {}", row.digest.path, change), {{*row.kind, row.scope}}, BuildDifferenceEvidence::Observed}
      );
    };
    auto left = baseline.entries.begin(), right = candidate.entries.begin();
    while (left != baseline.entries.end() || right != candidate.entries.end()) {
      if (
        right == candidate.entries.end() || (left != baseline.entries.end() && left->digest.path < right->digest.path)
      ) {
        note(*left++, "read by baseline only");
      } else if (left == baseline.entries.end() || right->digest.path < left->digest.path) {
        note(*right++, "read by candidate only");
      } else {
        if (left->kind != right->kind || left->scope != right->scope) {
          throw std::runtime_error(std::format("{} has conflicting comparison kinds", left->digest.path));
        }
        if (!left->digest.SameBytes(right->digest)) {
          note(*left, "digest changed");
        } else if (left->sources != right->sources) {
          note(*left, "reported by different build tools");
        }
        ++left;
        ++right;
      }
    }
    const auto actionDelta = [&](const BuildActionReads& a, const BuildActionReads& b) {
      const auto inputPath = [](const BuildReadEvidence& reads, std::size_t index) -> const auto& {
        return reads.entries[index].digest.path;
      };
      const auto leftPath = [&](auto index) -> const auto& {
        return inputPath(baseline, index);
      };
      const auto rightPath = [&](auto index) -> const auto& {
        return inputPath(candidate, index);
      };
      if (
        a.ordered == b.ordered && a.archiveMembers == b.archiveMembers &&
        std::ranges::equal(a.files, b.files, {}, leftPath, rightPath)
      ) {
        return;
      }
      if (a.ordered || b.ordered) {
        differences.push_back(
          {a.output + " linker input order or membership changed",
           {{BuildDifferenceKind::BuildFiles, {}}},
           BuildDifferenceEvidence::Observed}
        );
        return;
      }
      const auto add = [&](const BuildReadEvidence& side, auto index, std::string_view which) {
        const auto& input = side.entries[index];
        differences.push_back(
          {std::format("{} reads {} on {} only", a.output, input.digest.path, which),
           {{input.kind.value(), input.scope}},
           BuildDifferenceEvidence::Observed}
        );
      };
      auto before = a.files.begin(), after = b.files.begin();
      while (before != a.files.end() || after != b.files.end()) {
        if (after == b.files.end() || (before != a.files.end() && leftPath(*before) < rightPath(*after))) {
          add(baseline, *before++, "baseline");
        } else if (before == a.files.end() || rightPath(*after) < leftPath(*before)) {
          add(candidate, *after++, "candidate");
        } else {
          ++before;
          ++after;
        }
      }
    };
    auto baselineAction = baseline.actions.begin(), candidateAction = candidate.actions.begin();
    while (baselineAction != baseline.actions.end() && candidateAction != candidate.actions.end()) {
      if (baselineAction->output < candidateAction->output) {
        ++baselineAction;
      } else if (candidateAction->output < baselineAction->output) {
        ++candidateAction;
      } else {
        actionDelta(*baselineAction++, *candidateAction++);
      }
    }
    return differences;
  }

  void VerifyBuildProgramDigests(
    const BuildReadEvidence& reads,
    const SideFolders& folders
  )
  {
    std::unordered_map<std::filesystem::path, FilesRead::File> byPhysicalFile;
    for (const auto& row : reads.entries) {
      if ((row.sources & static_cast<std::uint8_t>(BuildReadSource::Program)) == 0) {
        continue;
      }
      std::error_code error;
      const auto original = WholePath(row.digest.path, folders);
      const auto physical = std::filesystem::canonical(original, error);
      if (error) {
        throw std::runtime_error(std::format("{} executable is missing before observation", row.digest.path));
      }
      const auto [file, fresh] = byPhysicalFile.try_emplace(physical);
      if (fresh) {
        file->second = DigestBuildInput(physical);
      }
      const auto& current = file->second;
      if (!current.there || !row.digest.SameBytes(current)) {
        throw std::runtime_error(std::format("{} executable changed before observation", row.digest.path));
      }
    }
  }
} // namespace benchmark_report
