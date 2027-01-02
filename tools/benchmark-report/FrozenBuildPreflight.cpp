// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#declared-differences
#include "FrozenBuildPreflight.h"

#include "BuildWorkspace.h"
#include "../project-rules/readers/read-build-text.h"

#include <algorithm>
#include <format>
#include <map>
#include <print>
#include <ranges>
#include <stdexcept>

namespace benchmark_report
{
  namespace
  {
    using enum BuildDifferenceKind;
    using enum BuildDifferenceEvidence;
    using CMakeCommands = architecture_check::Commands;
    using CMakeCommand = architecture_check::Command;
    constexpr std::string_view ToolCatalog = "cmake/settings/tools.cmake";
    constexpr std::string_view FfmpegOptions = "cmake/deps/ffmpeg/generated/all/ffmpeg-sources.cmake";

    struct FrozenGitScratch
    {
      const std::filesystem::path folder;
      const std::filesystem::path log;

      explicit FrozenGitScratch(
        const std::filesystem::path& root
      )
        : folder(std::filesystem::absolute(root) / "preflight-git")
        , log(folder / "output")
      {
        if (!std::filesystem::create_directory(folder)) {
          throw std::runtime_error("frozen-input preflight needs its own scratch directory: " + folder.string());
        }
      }

      ~FrozenGitScratch()
      {
        std::error_code error;
        std::filesystem::remove(log, error);
        std::filesystem::remove(folder, error);
      }
    };

    bool GitObjectName(
      const std::string_view name
    )
    {
      return (name.size() == 40 || name.size() == 64) && name.find_first_not_of("0123456789abcdef") == name.npos;
    }

    std::vector<BuildDifferenceLabel> PinLabels(
      const std::string_view name
    )
    {
      if (name == "llvm") {
        return {{Compiler, {}}, {Linker, {}}};
      }
      if (name == "msvc") {
        return {{Compiler, {}}, {Linker, {}}, {CxxLibrary, {}}, {CRuntime, {}}};
      }
      if (name == "llvm-source") {
        return {{CxxLibrary, {}}, {CRuntime, {}}};
      }
      if (name == "mingw-w64") {
        return {{Sdk, {}}, {CRuntime, {}}, {BuildTools, {}}};
      }
      if (name == "glibc" || name == "oldest-glibc" || name == "oldest-bionic") {
        return {{CRuntime, {}}};
      }
      if (name == "sdk" || name == "ndk" || name.starts_with("oldest-")) {
        return {{Sdk, {}}};
      }
      return {{BuildTools, {}}};
    }

    using CatalogRows = std::map<std::string, const CMakeCommand*>;

    CatalogRows IndexCatalog(
      const CMakeCommands& commands,
      const bool toolCatalog,
      const std::string_view path
    )
    {
      CatalogRows rows;
      for (const auto& command : commands) {
        const bool tool = toolCatalog && command.name == "scfa_tool";
        const bool library = toolCatalog && command.name == "scfa_library";
        const bool storedProfile = !toolCatalog && command.name == "scfa_stored_profile";
        const bool setting = !toolCatalog && (command.name == "scfa_setting" || command.name == "scfa_processor");
        if (!tool && !library && !setting && !storedProfile) {
          continue;
        }
        const auto name = storedProfile ? "profile selection" : command.At(tool ? 1 : 0);
        const auto key = tool ? command.At(0) + "/" + name : name;
        if (name.empty() || !command.function.empty() || !rows.emplace(key, &command).second) {
          throw std::runtime_error(std::format("{} has an ambiguous declaration for {}", path, key));
        }
      }
      return rows;
    }

    bool SameCatalogRow(
      const CMakeCommand& baseline,
      const CMakeCommand& candidate
    )
    {
      const auto token = [](const architecture_check::Word& word) {
        return std::pair{std::string_view(word.text), word.quoted};
      };
      return baseline.name == candidate.name && std::ranges::equal(baseline.words, candidate.words, {}, token, token);
    }

    std::vector<std::string_view> WithoutLldAsset(
      const CMakeCommand& row
    )
    {
      std::vector<std::string_view> key;
      key.reserve(row.words.size());
      for (std::size_t i = 0; i < row.words.size(); ++i) {
        const auto& word = row.words[i].text;
        if (
          (word == "URL" || word == "SHA256" || word == "FOLDER") && i + 2 < row.words.size() &&
          row.words[i + 1].text.ends_with("-lld")
        ) {
          i += 2;
        } else {
          key.push_back(word);
        }
      }
      return key;
    }

    void CompareCatalog(
      const std::string_view path,
      const CMakeCommands& baseline,
      const CMakeCommands& candidate,
      std::vector<BuildInputDifference>& differences
    )
    {
      const bool tools = path == ToolCatalog;
      const auto left = IndexCatalog(baseline, tools, path);
      const auto right = IndexCatalog(candidate, tools, path);
      auto before = left.begin(), after = right.begin();
      while (before != left.end() || after != right.end()) {
        const bool beforeOnly = after == right.end() || (before != left.end() && before->first < after->first);
        const bool afterOnly = before == left.end() || (after != right.end() && after->first < before->first);
        const auto& [key, row] = afterOnly ? *after : *before;
        if (beforeOnly || afterOnly || !SameCatalogRow(*before->second, *after->second)) {
          const bool library = row->name == "scfa_library";
          auto labels = tools && !library
            ? PinLabels(row->At(1))
            : std::vector<BuildDifferenceLabel>{{library ? Dependencies : Settings, row->At(0)}};
          if (row->name == "scfa_stored_profile") {
            labels = {{Profile, {}}};
          }
          if (
            tools && !beforeOnly && !afterOnly && row->At(1) == "llvm" &&
            WithoutLldAsset(*before->second) == WithoutLldAsset(*after->second)
          ) {
            labels = {{Linker, {}}};
          }
          const std::string subject = std::format("{} row {}", path, key);
          differences.push_back({subject, std::move(labels), tools ? DeclaredInput : PendingRead});
        }
        if (!afterOnly) {
          ++before;
        }
        if (!beforeOnly) {
          ++after;
        }
      }
    }

    std::string FfmpegOptimization(
      const CMakeCommands& commands
    )
    {
      std::string level;
      for (const auto& command : commands) {
        if (command.name != "set" || command.At(0) != "SCFA_FFMPEG_COMPILE") {
          continue;
        }
        for (const auto& word : command.words | std::views::drop(1)) {
          auto option = std::string_view(word.text);
          if (option.starts_with("/clang:")) {
            option.remove_prefix(7);
          }
          if (option.starts_with("-O")) {
            level = option;
          }
        }
      }
      return level;
    }

    std::string_view RawGitField(
      std::string_view& bytes
    )
    {
      const auto zero = bytes.find('\0');
      if (zero == bytes.npos || zero == 0) {
        throw std::runtime_error("invalid NUL-delimited frozen Git difference");
      }
      const auto field = bytes.substr(0, zero);
      bytes.remove_prefix(zero + 1);
      return field;
    }

    std::vector<BuildDifferenceLabel> GitPathLabels(
      const std::string_view path
    )
    {
      if (path.ends_with(".profdata") || path.starts_with("cmake/options/pgo/")) {
        return {{Profile, {}}};
      }
      if (path.starts_with("src/") && !path.ends_with(".cmake") && !path.ends_with("/CMakeLists.txt")) {
        return {{Sources, {}}};
      }
      if (path.starts_with("cmake/deps/")) {
        const auto suffix = path.substr(std::string_view("cmake/deps/").size());
        return {{BuildFiles, {}}, {Dependencies, std::string(suffix.substr(0, suffix.find('/')))}};
      }
      if (
        path.starts_with("cmake/") || path.ends_with(".cmake") || path.ends_with("CMakeLists.txt") ||
        path == "CMakePresets.json" || path == ".gitattributes"
      ) {
        return {{BuildFiles, {}}};
      }
      return {};
    }
  } // namespace

  FrozenBuildPreflight CompareFrozenBuildInputs(
    const std::filesystem::path& gitProgram,
    const std::filesystem::path& repository,
    const std::filesystem::path& scratch,
    const std::array<std::string_view, 2>& commits,
    const BuildDifferenceQuestion& question
  )
  {
    if (!gitProgram.is_absolute() || !std::filesystem::is_directory(scratch)) {
      throw std::runtime_error("preflight needs an absolute Git executable and an existing scratch directory");
    }
    const FrozenGitScratch gitScratch(scratch);
    BuildStudyPaths paths;
    paths.active = gitScratch.folder;
    auto environment = BuildEnvironment(paths, true);
    environment.emplace_back("GIT_OPTIONAL_LOCKS=0");
    const auto git = [&](const std::initializer_list<std::string_view> arguments) {
      std::vector<std::string> command{gitProgram.string(), "--no-replace-objects", "--no-lazy-fetch"};
      command.reserve(command.size() + arguments.size());
      for (const auto argument : arguments) {
        command.emplace_back(argument);
      }
      auto result = RunBuildCommand(repository, gitScratch.log, command, environment, BuildCommandAccounting::None);
      if (result.status != 0) {
        throw std::runtime_error(std::format("cannot inspect frozen Git inputs: {}", result.output));
      }
      return result.output;
    };
    FrozenBuildPreflight preflight;
    for (std::size_t i = 0; i < commits.size(); ++i) {
      const auto commit = commits[i];
      if (!GitObjectName(commit)) {
        throw std::runtime_error("preflight requires exact commit ids from the state resolver");
      }
      if (i == 1 && commit == commits.front()) {
        preflight.sourceTrees[i] = preflight.sourceTrees.front();
        continue;
      }
      const auto type = git({"cat-file", "-t", commit});
      if (type != "commit\n" && type != "commit\r\n") {
        throw std::runtime_error("preflight requires commit objects");
      }
      const auto tree = git({"ls-tree", "--full-tree", "--format=%(objecttype) %(objectname)", commit, "--", "src"});
      const auto end = tree.find_first_of("\r\n");
      if (!tree.starts_with("tree ") || !GitObjectName(std::string_view(tree).substr(5, end - 5))) {
        throw std::runtime_error(std::format("{} has no src tree", commit));
      }
      preflight.sourceTrees[i] = tree.substr(5, end - 5);
    }
    const auto raw = commits[0] == commits[1] ? std::string{}
                                              : git(
                                                  {"diff-tree",
                                                   "--no-commit-id",
                                                   "--no-renames",
                                                   "--no-abbrev",
                                                   "--no-ext-diff",
                                                   "--ignore-submodules=none",
                                                   "-r",
                                                   "-z",
                                                   "--raw",
                                                   commits[0],
                                                   commits[1]}
                                                );
    for (std::string_view files(raw); !files.empty();) {
      const auto header = RawGitField(files);
      const auto path = RawGitField(files);
      if (
        !header.starts_with(':') || header.size() < 2 || header[header.size() - 2] != ' ' ||
        std::string_view("ADMT").find(header.back()) == std::string_view::npos
      ) {
        throw std::runtime_error("unknown frozen Git difference record");
      }
      if (question.inputScope == BuildDifferenceQuestion::InputScope::SharedRecipeSources) {
        const bool comesFromSide = path.starts_with("src/") && !path.ends_with("/CMakeLists.txt") &&
          (!path.ends_with(".cmake") || path.ends_with("sources.cmake"));
        auto labels =
          comesFromSide ? std::vector<BuildDifferenceLabel>{{Sources, {}}} : std::vector<BuildDifferenceLabel>{};
        preflight.differences.push_back({std::string(path), std::move(labels), comesFromSide ? Observed : LeftOut});
        continue;
      }
      auto labels = GitPathLabels(path);
      if (!labels.empty() && labels.front().kind == Sources) {
        preflight.differences.push_back({std::string(path), std::move(labels), Observed});
        continue;
      }
      const bool settings = path.starts_with("cmake/settings/") && path.ends_with(".cmake");
      if (settings || path == FfmpegOptions) {
        const auto readSide = [&](const std::size_t side, const char absent) {
          if (header.back() == absent) {
            return CMakeCommands{};
          }
          const auto object = std::format("{}:{}", commits[side], path);
          return architecture_check::ReadCMake(std::string(path), git({"cat-file", "blob", object}));
        };
        const auto before = readSide(0, 'A');
        const auto after = readSide(1, 'D');
        if (settings) {
          CompareCatalog(path, before, after, preflight.differences);
        } else {
          const auto beforeLevel = FfmpegOptimization(before), afterLevel = FfmpegOptimization(after);
          if (!beforeLevel.empty() && !afterLevel.empty() && beforeLevel != afterLevel) {
            preflight.differences.push_back(
              {std::format("{} optimization {} -> {}", path, beforeLevel, afterLevel),
               {{Settings, "optimize"}},
               DeclaredInput}
            );
          }
        }
      }
      const bool awaitRead = settings || path == FfmpegOptions || path.starts_with("docs/") ||
        path.starts_with("tests/") || path.ends_with("/README.md");
      preflight.differences.push_back({std::string(path), std::move(labels), awaitRead ? PendingRead : DeclaredInput});
    }
    if (!question.settingOverride.empty()) {
      for (const auto& selector : question.selectors) {
        preflight.differences.push_back({question.settingOverride, {selector}, PendingRead});
      }
    }
    for (const auto& selector : question.selectors) {
      if (selector.kind != Sources && commits[0] != commits[1]) {
        preflight.differences.push_back({"configure and machine evidence", {selector}, PendingRead});
      }
    }
    preflight.judgment = JudgeBuildDifferences(question, preflight.differences, false);
    return preflight;
  }

  int RunFrozenBuildPreflight(
    const std::span<const std::string_view> arguments
  )
  try {
    if (arguments.size() < 5) {
      throw std::runtime_error("preflight needs Git, repository, scratch, baseline commit and candidate commit");
    }
    const auto question = ParseBuildDifferenceQuestion(arguments.subspan(5));
    const auto preflight =
      CompareFrozenBuildInputs(arguments[0], arguments[1], arguments[2], {arguments[3], arguments[4]}, question);
    std::println("Declared differences: {}", DescribeBuildDifferenceLabels(question.selectors));
    std::println("src tree | {} | {}", preflight.sourceTrees[0], preflight.sourceTrees[1]);
    for (const auto& difference : preflight.differences) {
      const auto state = difference.evidence == Observed ? "DIFFERENT"
        : difference.evidence == DeclaredInput           ? "DECLARATION"
        : difference.evidence == LeftOut                 ? "LEFT OUT"
                                                         : "READS PENDING";
      std::println("{} {:s} [{}]", state, difference.subject, DescribeBuildDifferenceLabels(difference.labels));
    }
    for (const auto& refusal : preflight.judgment.refusals) {
      std::println(stderr, "STOP preflight {}", refusal);
    }
    if (!preflight.judgment.pending.empty()) {
      std::println("Frozen declarations pending [{}]", DescribeBuildDifferenceLabels(preflight.judgment.pending));
    }
    return preflight.judgment.refusals.empty() ? 0 : 1;
  } catch (const std::exception& error) {
    std::println(stderr, "STOP preflight {}", error.what());
    return 1;
  }
} // namespace benchmark_report
