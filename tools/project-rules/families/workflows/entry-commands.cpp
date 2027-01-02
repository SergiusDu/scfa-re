// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Resolves executable command words from the CMake command files and parts rows.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "entry-commands.h"

#include "started-commands.h"

namespace architecture_check
{
  namespace
  {
    struct Catalog
    {
      std::set<std::string_view> commands{"help"};
      std::set<std::string_view> hows;
      std::set<std::string_view> parts{"all", "changed"};
      std::set<std::string_view> only;
    };

    Catalog ReadCatalog(
      const WorkflowTree& tree
    )
    {
      Catalog catalog;
      constexpr std::string_view folder = "cmake/launch/commands/";
      for (const auto& [path, words] : tree.cmake) {
        if (path.starts_with(folder) && path.ends_with(".cmake")) {
          const auto name = std::string_view(path).substr(folder.size(), path.size() - folder.size() - 6);
          if (!name.contains('/')) {
            catalog.commands.insert(name);
          }
        }
      }
      const auto file = tree.cmake.find("cmake/settings/parts.cmake");
      if (file == tree.cmake.end()) {
        return catalog;
      }
      const std::array rows{
        std::pair{"scfa_how", &catalog.hows},
        std::pair{"scfa_part", &catalog.parts},
        std::pair{"scfa_only", &catalog.only}
      };
      for (const auto& command : file->second) {
        const auto row = std::ranges::find(rows, std::string_view(command.name), &decltype(rows)::value_type::first);
        if (row != rows.end() && !command.words.empty()) {
          row->second->insert(command.words.front().text);
        }
      }
      return catalog;
    }

    bool Open(
      std::string_view value
    )
    {
      return !value.empty() && std::string_view("$%<{[.\\").contains(value.front());
    }

    std::string BadArgument(
      const Catalog& catalog,
      std::span<const Word> words
    )
    {
      const auto verb = WorkflowArgument(words.front());
      if (Open(verb)) {
        return {};
      }
      if (!catalog.commands.contains(verb)) {
        return "there is no command " + std::string(verb);
      }
      constexpr std::array takesPart{"build", "test", "play", "debug", "perf", "package"};
      if (!std::ranges::contains(takesPart, verb)) {
        return {};
      }
      const bool takesHow = !catalog.only.contains(verb);
      const auto at = [&](std::size_t index) {
        return index < words.size() ? WorkflowArgument(words[index]) : std::string_view{};
      };
      if (takesHow && !Open(at(1)) && !catalog.hows.contains(at(1))) {
        return std::string(verb) + " needs to know how";
      }
      const auto part = at(takesHow ? 2 : 1);
      if (
        !part.empty() && !Open(part) && !std::string_view("-/#").contains(part.front()) && !catalog.parts.contains(part)
      ) {
        return "there is no part " + std::string(part);
      }
      return {};
    }
  } // namespace

  void WorkflowCommandNames::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    const auto catalog = ReadCatalog(tree);
    for (const auto& file : tree.files) {
      VisitWorkflowSteps(file, [&](const WorkflowStep& step) {
        VisitWorkflowCommands(step, [&](std::span<const Word> words) {
          const auto call = WorkflowArgument(words.front());
          auto program = call.substr(call.find_last_of("/\\") + 1);
          if (program != "scfa" && program != "scfa.cmd") {
            return false;
          }
          words = words.subspan(1);
          while (!words.empty() && words.front().text.starts_with("--")) {
            words = words.subspan(1);
          }
          if (!words.empty()) {
            if (auto wrong = BadArgument(catalog, words); !wrong.empty()) {
              faults.push_back(
                {std::string(id),
                 file.path,
                 step.run->script.line,
                 {},
                 std::move(wrong),
                 "Use a command from scfa help"}
              );
            }
          }
          return false;
        });
      });
    }
  }
} // namespace architecture_check
