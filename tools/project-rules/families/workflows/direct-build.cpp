// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks the commands actually started by workflow and action steps.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "direct-build.h"

#include "../build/build-input.h"
#include "started-commands.h"

namespace architecture_check
{
  namespace
  {
    std::string_view ProgramName(
      std::string_view path
    )
    {
      path.remove_prefix(path.find_last_of("/\\") + 1);
      if (path.ends_with(".exe")) {
        path.remove_suffix(4);
      }
      return path;
    }

    bool Builds(
      std::string_view program,
      std::string_view option
    )
    {
      return (program == "cmake" && option == "--build") || (program == "ctest" && option.starts_with('-')) ||
        (program == "ninja" && option.starts_with("-C")) || program == "msbuild";
    }

    bool ScriptBuilds(
      const WorkflowTree& tree,
      std::string_view word
    )
    {
      if (!word.ends_with(".sh")) {
        return false;
      }
      const auto script = tree.entrySources.scripts.find(Normal(std::string(word)));
      if (script == tree.entrySources.scripts.end()) {
        return false;
      }
      return VisitWorkflowCommands(script->second, [](std::span<const Word> words) {
        const auto call = WorkflowArgument(words.front());
        const auto program = ProgramName(call);
        const auto option = words.size() > 1 ? WorkflowArgument(words[1]) : std::string_view{};
        return Builds(program, option) || (program == "cmake" && option == "--preset") ||
          ((program == "scfa" || program == "scfa.cmd") && (option == "build" || option == "test"));
      });
    }

    bool StartsBuild(
      const WorkflowTree& tree,
      const WorkflowFile& file,
      std::span<const Word> words
    )
    {
      const auto call = WorkflowArgument(words.front());
      const auto program = ProgramName(call);
      const auto option = words.size() > 1 ? WorkflowArgument(words[1]) : std::string_view{};
      if (Builds(program, option)) {
        return true;
      }
      if (file.kind == WorkflowKind::Action) {
        return false;
      }
      constexpr std::array tools{"cmake", "ctest", "ninja", "clang", "clang++", "clang-cl", "cargo", "go", "gradlew"};
      if (std::ranges::contains(tools, program)) {
        return true;
      }
      const bool shell = program == "sh" || program == "bash" || program == "zsh";
      return ScriptBuilds(tree, shell ? option : call);
    }
  } // namespace

  void DirectWorkflowBuild::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    for (const auto& file : tree.files) {
      VisitWorkflowSteps(file, [&](const WorkflowStep& step) {
        if (VisitWorkflowCommands(step, [&](const auto words) {
          return StartsBuild(tree, file, words);
        })) {
          faults.push_back(
            {std::string(id),
             file.path,
             step.run->script.line,
             {},
             "it builds or tests by itself",
             "Put the command in a check and call it with ./scfa check <part> --job <job>"}
          );
        }
      });
    }
  }
} // namespace architecture_check
