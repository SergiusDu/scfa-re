// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "BuildReadSources.h"
#include "LinkReadInputs.h"
#include "../../src/online/Json.h"
#include "ToolTextLine.h"

#include <algorithm>
#include <array>
#include <fstream>
#include <format>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>

namespace benchmark_report
{
  namespace fs = std::filesystem;
  namespace
  {
    using scfa::online::JsonNode;
    using enum BuildDifferenceKind;

    JsonNode ReadCMakeReply(
      const fs::path& file
    )
    {
      std::ifstream input(file, std::ios::binary);
      if (!input) {
        throw std::runtime_error("CMake did not write " + file.string());
      }
      const std::string contents{std::istreambuf_iterator<char>(input), {}};
      auto parsed = scfa::online::ParseJson(contents);
      if (!parsed || input.bad() || parsed->kind != JsonNode::Kind::Object) {
        throw std::runtime_error("invalid or incomplete CMake File API object " + file.string());
      }
      return std::move(*parsed);
    }

    std::vector<fs::path> ReadCMakeConfigureInputs(
      const fs::path& binary,
      const fs::path& source
    )
    {
      const auto reply = binary / ".cmake/api/v1/reply";
      fs::path index;
      for (const auto& file : fs::directory_iterator(reply)) {
        const auto name = file.path().filename().string();
        if (name.starts_with("index-") && name.ends_with(".json")) {
          if (!index.empty()) {
            throw std::runtime_error("CMake supplied multiple File API indexes in " + reply.string());
          }
          index = file.path();
        }
      }
      if (index.empty()) {
        throw std::runtime_error("CMake did not write its File API index in " + reply.string());
      }
      const auto list = ReadCMakeReply(index);
      const auto* replyFields = list.Get("reply");
      const auto* files = replyFields != nullptr ? replyFields->Get("cmakeFiles-v1") : nullptr;
      if (files == nullptr) {
        throw std::runtime_error("CMake did not report cmakeFiles-v1 in " + index.string());
      }
      const fs::path answer = files->String("jsonFile");
      if (answer.empty() || answer.has_parent_path()) {
        throw std::runtime_error("CMake did not name a cmakeFiles-v1 reply in " + index.string());
      }
      const auto report = ReadCMakeReply(reply / answer);
      const auto* inputs = report.Get("inputs");
      if (
        report.String("kind") != "cmakeFiles" || inputs == nullptr || inputs->kind != JsonNode::Kind::Array ||
        inputs->items.empty()
      ) {
        throw std::runtime_error("CMake did not supply configure inputs in " + answer.string());
      }
      std::vector<fs::path> paths;
      paths.reserve(inputs->items.size());
      for (const auto& input : inputs->items) {
        const fs::path path = input.String("path");
        if (path.empty()) {
          throw std::runtime_error("CMake configure input has no path in " + answer.string());
        }
        paths.push_back(source / path);
      }
      return paths;
    }

    BuildDifferenceKind BuildProgramKind(
      const fs::path& program
    )
    {
      auto name = program.filename().string();
      if (name.ends_with(".exe")) {
        name.resize(name.size() - 4);
      }
      if (
        name == "clang" || name == "clang++" || name == "clang-cl" || name == "gcc" || name == "g++" || name == "cc1" ||
        name == "cc1plus" || name == "cl" || name == "as" || name == "llvm-ml" || name == "ml" || name == "ml64" ||
        name.starts_with("clang-")
      ) {
        return Compiler;
      }
      if (
        name == "ld" || name == "link" || name == "lld" || name.starts_with("ld.") || name == "lld-link" ||
        name == "ar" || name == "lib" || name == "llvm-ar" || name == "llvm-lib" || name == "ranlib" ||
        name == "llvm-ranlib"
      ) {
        return Linker;
      }
      if (name == "rc" || name == "llvm-rc" || name == "mt" || name == "llvm-mt" || name.ends_with("windres")) {
        return Sdk;
      }
      return BuildTools;
    }

    struct BuildReadCollector
    {
      SideFolders folders;
      bool windows;
      BuildReadEvidence evidence;
      std::unordered_map<std::string, std::size_t> byTold{};
      std::unordered_map<std::string, std::size_t> byName{};
      std::unordered_map<fs::path, std::size_t> hashed{};

      std::size_t Add(
        const fs::path& original,
        BuildReadSource source,
        std::optional<BuildDifferenceKind> programKind = {}
      )
      {
        const auto sources = static_cast<std::uint8_t>(source);
        const auto again = [&](const std::size_t known) {
          auto& previous = evidence.entries[known];
          if (programKind && previous.kind != programKind) {
            previous.kind = programKind;
            previous.scope.clear();
          }
          previous.sources |= sources;
          return known;
        };
        const auto told = original.generic_string();
        if (const auto known = byTold.find(told); known != byTold.end()) {
          return again(known->second);
        }
        std::error_code error;
        const auto physical = fs::canonical(original, error);
        if (error || !fs::is_regular_file(physical, error)) {
          throw std::runtime_error(std::format("{} was reported as an input but has no readable file", told));
        }
        auto name = NameOfReadFile(original, physical, windows);
        Shorten(name, folders, windows);
        const auto [row, inserted] = byName.try_emplace(name, evidence.entries.size());
        byTold.emplace(told, row->second);
        if (!inserted) {
          return again(row->second);
        }
        const auto kind = programKind ? BuildDifferenceLabel{*programKind, {}} : FileReadKind(name, source);
        const auto [cached, fresh] = hashed.try_emplace(physical, row->second);
        auto digest = fresh ? DigestBuildInput(physical) : evidence.entries[cached->second].digest;
        if (!digest.there) {
          throw std::runtime_error(std::format("{} could not be digested", name));
        }
        if (fresh) {
          evidence.fileBytes += digest.size;
          ++evidence.filesHashed;
        }
        digest.path = std::move(name);
        evidence.entries.push_back({std::move(digest), kind.kind, kind.scope, sources});
        return row->second;
      }

      void AddProgram(
        const fs::path& program,
        BuildReadSource source
      )
      {
        Add(program, source, BuildProgramKind(program));
      }

      void Complete(
        BuildReadSource source
      )
      {
        evidence.complete |= static_cast<std::uint8_t>(source);
      }
    };

    void AppendCMakeReads(
      BuildReadCollector& collector,
      const BuildStudyPaths& paths,
      const BuildPlan& plan
    )
    {
      for (const auto& input : ReadCMakeConfigureInputs(paths.binary, paths.source)) {
        collector.Add(input, BuildReadSource::Configure);
      }
      std::istringstream cache(plan.cacheVariables);
      for (std::string entry; ReadToolTextLine(cache, entry);) {
        const auto fieldEnd = entry.find(':');
        const auto value = entry.find('=', fieldEnd);
        if (value == entry.npos) {
          continue;
        }
        const auto field = std::string_view(entry).substr(0, fieldEnd);
        const auto program = entry.substr(value + 1);
        if (CacheNamesProgram(field, program)) {
          const auto location = ResolveBuildExecutable(program, paths.binary, true);
          if (location.empty()) {
            throw std::runtime_error(std::format("CMake cached program {} has no executable {}", field, program));
          }
          collector.AddProgram(location, BuildReadSource::Configure);
          collector.AddProgram(location, BuildReadSource::Program);
        }
      }
      collector.Complete(BuildReadSource::Configure);
    }

    std::unordered_map<std::string, const NinjaDependencyRecord*> IndexNinjaReads(
      BuildReadCollector& collector,
      const std::span<const NinjaDependencyRecord> dependencies
    )
    {
      std::unordered_map<std::string, const NinjaDependencyRecord*> byOutput;
      for (const auto& report : dependencies) {
        std::string output(report.output);
        Shorten(output, collector.folders, collector.windows);
        if (report.valid && !byOutput.try_emplace(OutputName(output), &report).second) {
          throw std::runtime_error("Ninja repeated its dependency record for " + output);
        }
      }
      return byOutput;
    }

    void AppendCompileReads(
      BuildReadCollector& collector,
      const BuildPlan& plan,
      const std::unordered_map<std::string, const NinjaDependencyRecord*>& byOutput
    )
    {
      for (const auto& command : plan.commands.commands) {
        if (!IsNinjaCompile(command)) {
          continue;
        }
        const auto dependenciesOfObject = byOutput.find(command.output);
        if (dependenciesOfObject == byOutput.end() || dependenciesOfObject->second->inputs.empty()) {
          throw std::runtime_error("Ninja did not report a complete dependency list for " + command.output);
        }
        if (command.source.empty()) {
          throw std::runtime_error("Ninja did not report a source for " + command.output);
        }
        auto& reads = collector.evidence.actions.emplace_back(BuildActionReads{command.output, {}, false});
        reads.files.reserve(dependenciesOfObject->second->inputs.size() + 1);
        reads.files.push_back(collector.Add(WholePath(command.source, collector.folders), BuildReadSource::Compile));
        for (const auto input : dependenciesOfObject->second->inputs) {
          reads.files.push_back(
            collector.Add(WholePath(std::string(input), collector.folders), BuildReadSource::Compile)
          );
        }
      }
      for (const auto& response : plan.responseFiles) {
        collector.Add(response, BuildReadSource::Compile);
      }
      collector.Complete(BuildReadSource::Compile);
    }

    bool LinkOperand(
      const std::string_view word
    )
    {
      constexpr std::array<std::string_view, 15> extensions{
        ".o",
        ".obj",
        ".res",
        ".a",
        ".lib",
        ".so",
        ".dll",
        ".dylib",
        ".tbd",
        ".ld",
        ".lds",
        ".def",
        ".manifest",
        ".exp",
        ".rsp"
      };
      return std::ranges::any_of(
               extensions,
               [&](const auto extension) {
        return word.ends_with(extension);
      }
             ) ||
        word.contains(".so.");
    }

    void AppendLinkWords(
      BuildReadCollector& collector,
      const std::span<const std::string> words,
      std::vector<std::size_t>& files
    )
    {
      constexpr std::array<std::string_view, 7> fileOptions{
        "/def:", "/manifestinput:", "/wholearchive:", "/defaultlib:", "/natvis:", "/order:@", "--script="
      };
      for (std::size_t index = 0; index < words.size(); ++index) {
        const auto word = std::string_view(words[index]);
        if (word == "-o") {
          ++index;
          continue;
        }
        const auto separator = word.find_first_of(":=");
        auto option = separator == word.npos ? std::string{} : std::string(word.substr(0, separator + 1));
        std::ranges::transform(option, option.begin(), [](char letter) {
          return letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter - 'A' + 'a') : letter;
        });
        if (option == "/order:") {
          option += '@';
        }
        const bool namesFile = std::ranges::contains(fileOptions, option);
        const bool searchesLibraries = option == "/defaultlib:" || option == "/wholearchive:";
        const auto add = [&](const std::string_view path) {
          const auto whole = WholePath(std::string(path), collector.folders);
          if (fs::is_regular_file(whole)) {
            files.push_back(collector.Add(whole, BuildReadSource::Link));
          } else if (path.starts_with("<") || fs::path(path).has_parent_path() || (namesFile && !searchesLibraries)) {
            throw std::runtime_error("link command names a missing input " + std::string(path));
          }
        };
        if (namesFile) {
          add(word.substr(option.size()));
        } else if (word.starts_with('@')) {
          add(word.substr(1));
        } else if (option.empty() && !word.starts_with('-') && LinkOperand(word)) {
          add(word);
        } else if (word.size() > 2 && word[1] == ':' && LinkOperand(word)) {
          add(word);
        }
      }
    }

    void AppendLinkReads(
      BuildReadCollector& collector,
      const BuildPlan& plan,
      const std::unordered_map<std::string, const NinjaDependencyRecord*>& byOutput
    )
    {
      std::size_t reported = 0;
      for (const auto& command : plan.commands.commands) {
        const bool archive =
          command.ninjaRule.contains("_STATIC_LIBRARY_LINKER_") || command.ninjaRule.contains("_ARCHIVER_");
        if (!archive && !command.ninjaRule.contains("_LINKER_")) {
          continue;
        }
        auto& reads = collector.evidence.actions.emplace_back(BuildActionReads{command.output, {}, true});
        if (!archive) {
          const auto known = byOutput.find(command.output);
          const auto dependencies = known == byOutput.end() ? std::span<const std::string_view>{}
                                                            : std::span<const std::string_view>(known->second->inputs);
          const auto paths = ReadLinkInputList(
            WholePath(command.output, collector.folders), collector.folders.WhereItWasBuilt(), dependencies
          );
          for (const auto& input : paths) {
            if (!input.member.empty()) {
              reads.archiveMembers.push_back({reads.files.size(), input.member});
            }
            reads.files.push_back(
              collector.Add(WholePath(input.file.generic_string(), collector.folders), BuildReadSource::Link)
            );
          }
          ++reported;
        }
        AppendLinkWords(collector, plan.commands.lists.at(command.list), reads.files);
        if (LinkOperand(command.source)) {
          reads.files.push_back(collector.Add(WholePath(command.source, collector.folders), BuildReadSource::Link));
        }
      }
      if (reported == 0) {
        throw std::runtime_error("Ninja's product plan names no link with a tool-written input list");
      }
      collector.Complete(BuildReadSource::Link);
    }

    void AppendWindresPrograms(
      BuildReadCollector& collector,
      const BuildStudyPaths& paths,
      const BuildPlan& plan
    )
    {
      std::unordered_set<std::uint32_t> queried;
      for (const auto& command : plan.commands.commands) {
        if (!command.ninjaRule.starts_with("RC_COMPILER_") || !queried.insert(command.list).second) {
          continue;
        }
        const auto& words = plan.commands.lists.at(command.list);
        const auto driver = std::ranges::find_if(words, [](const auto& word) {
          const auto name = fs::path(word).filename();
          return name == "llvm-windres" || name == "llvm-windres.exe";
        });
        if (driver == words.end()) {
          continue;
        }
        const auto windres = WholePath(*driver, collector.folders);
        std::vector<std::string> query{windres.string(), "-###", "-O", "coff"};
        for (auto option = std::next(driver); option != words.end() && *option != "&&"; ++option) {
          if (*option == "--preprocessor" || *option == "--target") {
            query.push_back(*option++);
            if (option == words.end()) {
              throw std::runtime_error("missing resource driver operand for " + command.output);
            }
            query.push_back(*option);
          } else if (option->starts_with("--preprocessor=") || option->starts_with("--target=")) {
            query.push_back(*option);
          }
        }
        query.push_back(WholePath(command.source, collector.folders).string());
        query.push_back(WholePath(command.output, collector.folders).string());
        const auto answer = RequireBuildCommand(paths, query, false, false, paths.binary).output;
        const auto begin = answer.find_first_not_of(" \t");
        if (begin == answer.npos || answer[begin] != '"') {
          throw std::runtime_error("the resource compiler did not name its preprocessor for " + command.output);
        }
        const auto child = SplitCommand(answer, collector.windows);
        const auto program = ResolveBuildExecutable(child.front(), paths.binary, true);
        if (program.empty()) {
          throw std::runtime_error("cannot resolve resource preprocessor " + child.front());
        }
        collector.AddProgram(program, BuildReadSource::Program);
      }
    }
  } // namespace

  BuildReadEvidence CollectBuildReads(
    const BuildStudyPaths& paths,
    const BuildPlan& plan,
    const std::span<const NinjaDependencyRecord> dependencies,
    const std::span<const std::string> environment
  )
  {
    BuildReadCollector collector{
      {paths.binary.string(), paths.source.string()}, BuildCommandsUseWindowsSyntax(), {}, {}, {}
    };
    AppendCMakeReads(collector, paths, plan);
    const auto byOutput = IndexNinjaReads(collector, dependencies);
    AppendCompileReads(collector, plan, byOutput);
    AppendLinkReads(collector, plan, byOutput);
    collector.AddProgram(paths.cmake, BuildReadSource::Program);
    for (const auto* name : {&plan.ninja, &plan.compiler, &plan.cCompiler, &plan.linker, &plan.cache}) {
      if (!name->empty() && !name->ends_with("-NOTFOUND")) {
        const auto program = ResolveBuildExecutable(*name, paths.binary, true);
        if (program.empty()) {
          throw std::runtime_error("CMake selected an unresolved build program " + *name);
        }
        collector.AddProgram(program, BuildReadSource::Program);
      }
    }
    for (const auto& program : plan.plannedPrograms) {
      collector.AddProgram(program, BuildReadSource::Program);
    }
    for (const auto& command : plan.driverPrograms) {
      for (const auto& name : command) {
        const auto program = ResolveBuildExecutable(name, paths.binary, true);
        if (program.empty()) {
          throw std::runtime_error("compiler driver named an unresolved program " + name);
        }
        collector.AddProgram(program, BuildReadSource::Program);
      }
    }
    AppendWindresPrograms(collector, paths, plan);
    collector.Complete(BuildReadSource::Program);
    AppendBuildEnvironmentReads(collector.evidence, environment);
    SortBuildReadEntries(collector.evidence);
    return std::move(collector.evidence);
  }
} // namespace benchmark_report
