// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks workflow build settings against the CMake modes and write rows.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "tool-values.h"

#include "started-commands.h"
#include "tool-rows.h"

namespace architecture_check
{
  namespace
  {
    std::string_view WorkflowOptionName(
      std::string_view argument
    )
    {
      if (argument.starts_with("-D"))
        argument.remove_prefix(2);
      return argument.substr(0, argument.find_first_of("=:"));
    }

    bool CompilerOrLinkerFlag(
      std::string_view argument
    )
    {
      constexpr std::array complete{
        "-O0", "-O1", "-O2", "-O3", "-Os", "-Oz", "-Ofast", "/O1", "/O2", "/Od", "/Ox", "/GL"
      };
      constexpr std::array prefixes{
        "-march=", "-mcpu=", "-mtune=", "-flto", "-ffast-math", "-ffp-", "-fprofile-", "/arch:", "/LTCG"
      };
      return std::ranges::contains(complete, argument) || std::ranges::any_of(prefixes, [&](std::string_view prefix) {
        return argument.starts_with(prefix);
      });
    }

    bool WorkflowCompilerOption(
      std::string_view name
    )
    {
      constexpr std::array flags{"CFLAGS", "CXXFLAGS", "LDFLAGS", "CPPFLAGS", "CMAKE_BUILD_TYPE"};
      return std::ranges::contains(flags, name) ||
        (name.starts_with("CMAKE_") && (name.contains("_FLAGS") || name.starts_with("CMAKE_INTERPROCEDURAL")));
    }

    bool WorkflowModeOption(
      std::string_view name
    )
    {
      constexpr std::array names{"SCFA_MODE", "SCFA_PROCESSOR", "SCFA_PGO_PROFILE"};
      return std::ranges::contains(names, name);
    }

    bool ExactWorkflowVersion(
      std::span<const Word> words
    )
    {
      const auto variable = [](std::string_view text) {
        return text.starts_with('$') &&
          (text.contains("VERSION") || text.contains("Version") || text.contains("version") ||
           text.starts_with("$installed") || text.starts_with("${installed"));
      };
      constexpr std::array tests{"[", "[[", "test"};
      constexpr std::array shellOperators{"=", "==", "!="};
      constexpr std::array numericOperators{"-eq", "-ne", "-le", "-lt"};
      const auto program = WorkflowArgument(words.front());
      const bool shellTest = std::ranges::contains(tests, program);
      if (!shellTest && !variable(program)) {
        return false;
      }
      for (std::size_t at = 1; at + 1 < words.size(); ++at) {
        const auto op = WorkflowArgument(words[at]);
        if (
          variable(WorkflowArgument(words[at - 1])) &&
          ((shellTest && std::ranges::contains(shellOperators, op)) || std::ranges::contains(numericOperators, op))
        ) {
          return true;
        }
      }
      return false;
    }
  } // namespace

  void WorkflowToolValues::JudgeOptions(
    const Facts& tree,
    Faults& faults
  )
  {
    std::set<std::string_view> switches;
    if (const auto modes = tree.cmake.find("cmake/settings/modes.cmake"); modes != tree.cmake.end()) {
      for (const auto& row : modes->second) {
        if (row.name == "scfa_switch" && row.words.size() >= 2 && !row.words[1].text.empty()) {
          switches.insert(row.words[1].text);
        }
      }
    }
    const auto rows = WorkflowToolRows(tree);
    const auto fault = [&](std::string_view file, int line, std::string found) {
      faults.push_back(
        {std::string(id), std::string(file), line, {}, std::move(found), "Take compiler options from the preset"}
      );
    };
    const auto operands = [&](std::string_view file, int line, std::span<const Word> words, bool workflow) {
      for (const auto& word : words) {
        const auto option = WorkflowArgument(word);
        if (WorkflowMayWrite(rows, file, option)) {
          continue;
        }
        const auto name = WorkflowOptionName(option);
        if (option.starts_with("-D") && option.contains('=') && switches.contains(name)) {
          fault(file, line, "-D" + std::string(name) + "= by hand");
        } else if (workflow && WorkflowCompilerOption(name)) {
          fault(file, line, "flags for the compiler or the linker");
        } else if (workflow && WorkflowModeOption(name) && option.starts_with("-D")) {
          fault(file, line, "a mode, a processor or a profile of a build");
        } else if (workflow && CompilerOrLinkerFlag(option)) {
          fault(file, line, "an option of the compiler or the linker");
        }
      }
    };
    for (const WorkflowFile& file : tree.files) {
      const auto env = [&](const std::optional<WorkflowMap>& map) {
        if (!map)
          return;
        for (const auto& [name, value] : map->value) {
          if (WorkflowMayWrite(rows, file.path, name + ": " + value.text)) {
            continue;
          }
          if (WorkflowCompilerOption(name)) {
            fault(file.path, value.line, "flags for the compiler or the linker");
            continue;
          }
          std::vector<Word> words;
          auto text = std::string_view(value.text);
          for (auto begin = text.find_first_not_of(" \t\r\n"); begin != text.npos;
               begin = text.find_first_not_of(" \t\r\n")) {
            text.remove_prefix(begin);
            const auto token = text.substr(0, text.find_first_of(" \t\r\n"));
            words.push_back({std::string(token)});
            text.remove_prefix(token.size());
          }
          operands(file.path, value.line, words, true);
        }
      };
      env(file.env);
      for (const WorkflowJob& job : file.jobs)
        env(job.env);
      VisitWorkflowSteps(file, [&](const WorkflowStep& step) {
        env(step.env);
        env(step.inputs);
        VisitWorkflowCommands(step, [&](std::span<const Word> words) {
          operands(file.path, step.run->script.line, words, true);
          if (ExactWorkflowVersion(words)) {
            faults.push_back(
              {std::string(id),
               file.path,
               step.run->script.line,
               {},
               "asks for one exact version, or has an upper end",
               "Check only the minimum version from the tool row"}
            );
          }
          return false;
        });
      });
    }
    for (const auto& [path, commands] : tree.cmake) {
      if (!path.starts_with("cmake/launch/checks/"))
        continue;
      for (const Command& command : commands) {
        operands(path, command.line, command.words, false);
      }
    }
  }
} // namespace architecture_check
