// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The least CMake is said in the first line of each script and project, and nobody else asks for a version.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "text-rules.h"

#include <algorithm>

namespace architecture_check
{
  namespace
  {
    constexpr const char* kTools = "cmake/settings/tools.cmake";

    bool AsksVersion(
      const Command& command
    )
    {
      return std::ranges::any_of(command.words, [](const Word& word) {
        std::string_view name = word.text;
        if (name.starts_with("${")) {
          name.remove_prefix(2);
        }
        if (name.ends_with('}')) {
          name.remove_suffix(1);
        }
        return name == "CMAKE_VERSION" || name == "CMAKE_MAJOR_VERSION" || name == "CMAKE_MINOR_VERSION" ||
          name == "CMAKE_PATCH_VERSION";
      });
    }
  } // namespace

  void CMakeLeast::Judge(
    const Facts& input,
    Faults& faults
  )
  {
    const auto& tree = input.tree;
    std::set<std::string> started; // with -P
    ForEachCMake(tree, [&](const std::string& name, const Commands& commands) {
      for (const Command& command : commands) {
        for (std::size_t at = 1; at < command.words.size(); ++at) {
          if (command.At(at - 1) == "-P") {
            started.insert(Resolve(tree, name, command.At(at)));
          }
        }
      }
    });
    ForEachCMake(tree, [&](const std::string& name, const Commands& commands) {
      if (name == kLeast || name == kAnyCMake) {
        return;
      }
      const auto wrong = [&](const int line, const std::string& found, const std::string& next) {
        faults.push_back({"cmake-least", name, line, "version", found, next});
      };
      bool says = false;
      bool first = true;
      for (const Command& command : commands) {
        const bool passes = command.name == "include_guard";
        if (SaysTheLeast(tree, name, command)) {
          says = true;
          if (!first) {
            wrong(command.line, "the least CMake is not said in the first line", "Put this line before all others");
          }
        } else if (
          command.name == "cmake_policy" ||
          (command.name == "cmake_minimum_required" && command.At(1) != "${CMAKE_MINIMUM_REQUIRED_VERSION}")
        ) {
          wrong(
            command.line,
            command.name + "(" + Line(command) + ") is a second least CMake",
            std::string("Take ") + kLeast +
              " as the first line of a script or project; a module has the policies of who includes it"
          );
        } else if (
          !BringsCMake(name) && // the two that bring the right one have to ask for it
          (command.name == "if" || command.name == "elseif") && AsksVersion(command)
        ) {
          wrong(
            command.line,
            command.name + "(" + Line(command) + ") asks which CMake runs",
            "Write only what the least one can"
          );
        }
        first = first && passes;
      }
      const bool project = std::ranges::any_of(commands, [](const Command& command) {
        return command.name == "project";
      });
      if (!says && (project || started.contains(name))) {
        wrong(
          1, "a script or project that does not say the least CMake", std::string("Its first line includes ") + kLeast
        );
      }
    });
    // The presets are read before any file of CMake, so they repeat the number.
    const auto tools = tree.texts.find(kTools);
    const auto presets = tree.texts.find(kPresets);
    if (tools == tree.texts.end() || presets == tree.texts.end()) {
      return;
    }
    const auto& rows = CommandsIn(tree, kTools);
    const auto release = std::ranges::find_if(rows, [](const auto& command) {
      return command.name == "scfa_tool" && command.At(0) == "ALL" && command.At(1) == "cmake" &&
        command.At(2) == "RELEASE" && command.words.size() >= 4;
    });
    const auto wanted = release == rows.end() ? "" : release->At(3);
    if (wanted.empty() || !std::ranges::all_of(wanted, [](const char c) {
      return AsciiDigit(c) || c == '.';
    })) {
      faults.push_back(
        {"cmake-least",
         kTools,
         1,
         "version",
         "no row ALL cmake with its RELEASE",
         "Write scfa_tool(ALL cmake RELEASE <number>"}
      );
      return;
    }
    if (tree.presetMinimum != wanted) {
      faults.push_back(
        {"cmake-least",
         kPresets,
         1,
         "version",
         "cmakeMinimumRequired is not " + wanted,
         std::string("Write that number, RELEASE of ALL cmake in ") + kTools}
      );
    }
  }
} // namespace architecture_check
