// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Projects, configuration hooks and script entry points resolve against the build inventory.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "../../build/facts.h"

#include "../../../readers/read-build-text.h"

#include <array>

namespace architecture_check
{
  namespace
  {
    bool BuiltinModule(
      const std::string_view word
    )
    {
      static constexpr std::array modules{
        "CTest",
        "CheckCXXSourceCompiles",
        "CheckCSourceCompiles",
        "CheckIncludeFile",
        "ExternalProject",
        "FetchContent",
        "GenerateExportHeader",
        "ProcessorCount"
      };
      return std::ranges::contains(modules, word);
    }

    bool IsProjectHook(
      const std::string_view key
    )
    {
      return key == "CMAKE_MODULE_PATH" || key == "CMAKE_PROJECT_TOP_LEVEL_INCLUDES" ||
        key == "CMAKE_PROJECT_INCLUDE" || key == "CMAKE_PROJECT_INCLUDE_BEFORE" ||
        key == "CMAKE_USER_MAKE_RULES_OVERRIDE" || key.starts_with("CMAKE_USER_MAKE_RULES_OVERRIDE_") ||
        (key.starts_with("CMAKE_PROJECT_") && (key.ends_with("_INCLUDE") || key.ends_with("_INCLUDE_BEFORE")));
    }

    template <class Visit>
    void ReadHooks(
      const Command& command,
      const Visit& visit
    )
    {
      std::size_t first = 1;
      auto key = command.At(0);
      if (command.name == "list" && (key == "APPEND" || key == "PREPEND" || key == "INSERT")) {
        first = key == "INSERT" ? 3 : 2;
        key = command.At(1);
      } else if (command.name == "set" && key.starts_with("CACHE{") && key.ends_with('}')) {
        key = key.substr(6, key.size() - 7);
        while (first < command.words.size() && command.At(first) != "VALUE") {
          ++first;
        }
        ++first;
      } else if (
        command.name == "set_property" && key == "CACHE" && command.At(2) == "PROPERTY" && command.At(3) == "VALUE"
      ) {
        key = command.At(1);
        first = 4;
      } else if (command.name != "set") {
        return;
      }
      if (!IsProjectHook(key)) {
        return;
      }
      for (std::size_t at = first; at < command.words.size(); ++at) {
        std::string_view word = command.words[at].text;
        if (word == "CACHE" || word == "PARENT_SCOPE") {
          break;
        }
        while (!word.empty()) {
          const auto end = std::min(word.find(';'), word.size());
          if (end != 0) {
            visit(std::string(word.substr(0, end)));
          }
          word.remove_prefix(std::min(end + 1, word.size()));
        }
      }
    }
  } // namespace

  void ReadCMakeUses(
    const BuildInput& tree,
    const LayerGraph& graph,
    std::vector<CMakeUse>& uses,
    const ReferenceReader& readReferenced
  )
  {
    const auto add = [&](const std::string& file, const int line, std::string word, const CMakeUseKind kind) {
      std::string path = word;
      if (kind == CMakeUseKind::PresetInclude || kind == CMakeUseKind::Toolchain) {
        if (path.starts_with("${sourceDir}/")) {
          path.replace(0, std::string_view("${sourceDir}").size(), "${PROJECT_SOURCE_DIR}");
        } else if (path.starts_with("${fileDir}/")) {
          path.replace(0, std::string_view("${fileDir}").size(), "${CMAKE_CURRENT_LIST_DIR}");
        }
      }
      auto target = Resolve(tree, file, std::move(path));
      if (kind == CMakeUseKind::Include && target.empty() && BuiltinModule(word)) {
        return std::string{};
      }
      const long other = target.empty() ? -1 : LayerOf(graph.rows, target);
      uses.push_back({file, line, std::move(word), target, LayerOf(graph.rows, file), other, kind});
      return target;
    };
    const auto read = [&](const Command& command) {
      const auto& file = command.file;
      for (std::size_t at = 0; at < command.words.size(); ++at) {
        const auto& word = command.words[at];
        const bool first = at == 0 && (command.name == "include" || command.name == "add_subdirectory");
        if (first || (at > 0 && command.words[at - 1].text == "-P")) {
          const int line = command.name == "sh" ? LineAt(tree.texts.at(file), word.begin) : command.line;
          add(file, line, word.text, first ? CMakeUseKind::Include : CMakeUseKind::Script);
        }
      }
      ReadHooks(command, [&](auto word) {
        add(file, command.line, std::move(word), CMakeUseKind::Hook);
      });
    };
    for (const Command& command : graph.commands) {
      read(command);
    }
    for (const auto& [file, commands] : tree.commands) {
      if (file.ends_with(".sh")) {
        for (const Command& command : commands) {
          read(command);
        }
      }
    }

    std::vector<std::string> presets{kPresets};
    std::set<std::string> seen{kPresets};
    for (std::size_t at = 0; at < presets.size(); ++at) {
      const auto file = presets[at];
      const auto follow = [&](const std::string& text) {
        for (const auto& path : ReadPresetPaths(text)) {
          const bool include = path.kind == PresetPathKind::Include;
          const auto target =
            add(file, path.line, path.path, include ? CMakeUseKind::PresetInclude : CMakeUseKind::Toolchain);
          if (include && !target.empty() && seen.insert(target).second) {
            presets.push_back(target);
          }
        }
      };
      if (const auto found = tree.texts.find(file); found != tree.texts.end()) {
        follow(found->second);
      } else if (readReferenced && tree.names.contains(file) && !tree.links.contains(file)) {
        if (const auto extra = readReferenced(file)) {
          follow(*extra);
        }
      }
    }
  }
} // namespace architecture_check
