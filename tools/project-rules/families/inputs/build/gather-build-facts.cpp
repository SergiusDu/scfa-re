// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads once and resolves references against the inventory. Samples take the same path.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "../registry.h"
#include "../../build/facts.h"
#include "../../selectors.h"
#include "../../../readers/local-operands.h"
#include "../../build/build-policy.h"
#include "../../build/generated-edges.h"
#include "../../build/dispatch.h"
#include "../../../readers/read-build-text.h"

#include <algorithm>
#include <cctype>

namespace architecture_check
{
  namespace
  {
    bool StartsBuildOrShell(
      const Command& command
    )
    {
      if (!command.expanded || command.name != "execute_process") {
        return false;
      }
      for (std::size_t at = 0; at + 1 < command.words.size(); ++at) {
        if (command.words[at].text != "COMMAND") {
          continue;
        }
        const std::string_view program = command.words[at + 1].text;
        const auto name = program.substr(program.find_last_of("/\\") + 1);
        const auto argument = command.At(at + 2);
        if (
          name.ends_with(".sh") || name == "sh" || name == "bash" || name == "zsh" ||
          ((name == "cmake" || name == "cmake.exe" || name == "${CMAKE_COMMAND}") && argument == "--build")
        ) {
          return true;
        }
      }
      return false;
    }

    void ReadCppUses(
      const BuildInput& tree,
      const CppFile& file,
      std::vector<CppUse>& uses
    )
    {
      const auto folder = file.path.substr(0, file.path.rfind('/') + 1);
      for (const auto& include : file.includes) {
        if (include.path.empty()) {
          uses.push_back({file.path, include.line, {}});
          continue;
        }
        std::string path(include.path);
        std::ranges::replace(path, '\\', '/');
        std::string target = include.quoted ? Normal(std::string(folder) + path) : path;
        if (!include.quoted || !tree.names.contains(target)) {
          target = Normal(path);
        }
        if (!tree.names.contains(target) && (target.starts_with("moho/") || target.starts_with("scfa/"))) {
          target.insert(0, "src/");
        }
        if (tree.names.contains(target)) {
          uses.push_back({file.path, include.line, std::move(target), true});
        }
      }
    }
  } // namespace

  LayerGraph ReadLayerGraph(
    const BuildInput& tree,
    const Rows& rows,
    const ReferenceReader& read
  )
  {
    LayerGraph result{rows, {}, {}, {}, {}, {}, {}, {}};
    ForEachCMake(tree, [&](const std::string&, const Commands& file) {
      ReadDispatch(file, rows, result.commands, result.opaque);
    });
    std::set<std::string> loaded;
    for (std::size_t at = 0; at < result.commands.size(); ++at) {
      const auto& command = result.commands[at];
      if (command.name != "include" || command.words.empty() || IsCMake(command.words.front().text)) {
        continue;
      }
      const auto file = Resolve(tree, command.file, command.words.front().text);
      if (!file.empty() && !IsCMake(file) && loaded.insert(file).second) {
        if (const auto text = tree.texts.find(file); text != tree.texts.end()) {
          ReadDispatch(ReadCMake(file, text->second), rows, result.commands, result.opaque);
        } else if (read && !tree.links.contains(file)) {
          if (const auto extra = read(file)) {
            ReadDispatch(ReadCMake(file, *extra), rows, result.commands, result.opaque);
          }
        }
      }
    }
    for (const auto& command : result.commands) {
      if (command.name == "project" && command.file.ends_with("/CMakeLists.txt")) {
        result.targetProjects.insert(command.file.substr(0, command.file.rfind('/') + 1));
      }
    }
    result.operands = ReadLocalOperands(result.commands);
    for (std::size_t at = 0; at < result.commands.size(); ++at) {
      const auto& command = result.commands[at];
      if (command.file.starts_with("tests/launch/")) {
        continue;
      }
      std::string name = command.At(0);
      if ((command.name == "function" || command.name == "macro") && !name.empty() && !name.contains('$')) {
        std::ranges::transform(name, name.begin(), [](const unsigned char c) {
          return static_cast<char>(std::tolower(c));
        });
        result.functions[name].insert(command.file);
      } else if (DeclaresTarget(command.name)) {
        for (const auto& target : ResolveOperand(result.operands[at], name)) {
          const auto prefix = OperandPrefix(target);
          if (!prefix.empty()) {
            auto& definitions = prefix == target ? result.targets : result.targetPrefixes;
            definitions[std::string(prefix)].insert(command.file);
          }
        }
      }
    }
    return result;
  }

  std::set<std::string> TargetOwners(
    const LayerGraph& graph
  )
  {
    std::set<std::string> owners;
    for (const auto& [name, files] : graph.targets) {
      long layer = static_cast<long>(graph.rows.layers.size());
      for (const auto& file : files) {
        const auto rank = LayerOf(graph.rows, file);
        if (rank >= 0 && TargetProject(graph, file).empty()) {
          layer = std::min(layer, rank);
        }
      }
      if (layer < static_cast<long>(graph.rows.layers.size())) {
        owners.insert(name + "|" + graph.rows.layers[static_cast<std::size_t>(layer)]);
      }
    }
    return owners;
  }

  LayerFacts ReadLayerFacts(
    const BuildInput& tree,
    const LayerGraph& graph,
    const std::span<const CppFile> checks,
    const ReferenceReader& read
  )
  {
    LayerFacts facts{graph.rows.layers, {}, {}, {}, checks};
    ReadCMakeUses(tree, graph, facts.cmake, read);

    std::map<std::string_view, std::set<std::string_view>> types;
    for (const auto& file : checks) {
      if (file.path.starts_with(kArchitecture)) {
        for (const auto& type : file.types) {
          types[type.text].insert(file.path);
        }
      }
    }
    for (const auto& cpp : checks) {
      if (!cpp.path.starts_with(kArchitecture)) {
        continue;
      }
      facts.sources.push_back(cpp.path);
      ReadCppUses(tree, cpp, facts.cpp);
      std::set<std::pair<int, std::string_view>> seen;
      for (const auto& name : cpp.names) {
        const auto definition = types.find(name.text);
        if (definition == types.end() || !seen.emplace(name.line, name.text).second) {
          continue;
        }
        for (const auto owner : definition->second) {
          if (owner != cpp.path) {
            facts.cpp.push_back({cpp.path, name.line, std::string(owner)});
          }
        }
      }
    }
    return facts;
  }

  BareMarks ReadBareMarks(
    const Rows& rows
  )
  {
    BareMarks bare;
    for (const auto& [function, marks] : rows.marks) {
      for (const std::string& command : marks.standsFor) {
        bare[command].emplace_back(function, marks.liesIn);
      }
    }
    return bare;
  }

  std::vector<BuildFileFacts> ReadBuildFiles(
    const BuildInput& tree,
    const Rows& rows,
    const BareMarks& bare
  )
  {
    std::vector<BuildFileFacts> files;
    const auto add = [&](const std::string& name, const std::string* text, const bool namesFile) {
      if (!IsBuildFile(name)) {
        return;
      }
      const auto found = tree.commands.find(name);
      const std::span<const Command> commands =
        found == tree.commands.end() ? std::span<const Command>{} : std::span<const Command>(found->second);
      files.push_back({name, text, commands, rows.marks, bare, namesFile});
    };
    for (const auto& name : tree.names) {
      const auto text = tree.texts.find(name);
      add(name, text == tree.texts.end() ? nullptr : &text->second, true);
    }
    for (const auto& [name, text] : tree.texts) {
      if (!tree.names.contains(name)) {
        add(name, &text, false);
      }
    }
    return files;
  }

  BuildFileContexts ReadFileContexts(
    const BuildInput& tree,
    const Rows& rows,
    const std::span<const BuildFileFacts> files,
    const std::span<const Command> expanded
  )
  {
    BuildFileContexts context;
    std::map<std::string, Commands> starts;
    for (const auto& command : expanded) {
      if (StartsBuildOrShell(command)) {
        starts[command.file].push_back(command);
      }
    }
    context.files.reserve(files.size());
    for (const auto& file : files) {
      const auto* entry = file.name.starts_with("cmake/") || !IsCMake(file.name) ? nullptr : EntryOf(rows, file.name);
      context.files.push_back(
        {file,
         entry == nullptr ? nullptr : &entry->second,
         !file.commands.empty() && SaysTheLeast(tree, file.name, file.commands.front()),
         {}}
      );
      if (const auto found = starts.find(file.name); found != starts.end()) {
        context.files.back().embeddedStarts = std::move(found->second);
      }
    }
    return context;
  }
} // namespace architecture_check
