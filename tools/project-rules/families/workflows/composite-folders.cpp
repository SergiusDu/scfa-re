// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Reads composite run commands and CMake operands to enforce checkout ownership.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "composite-folders.h"

#include "started-commands.h"

namespace architecture_check
{
  namespace
  {
    bool ActionRoot(
      std::string_view directory
    )
    {
      return directory == "$GITHUB_ACTION_PATH/../../.." || directory == "${GITHUB_ACTION_PATH}/../../.." ||
        directory == "${{ github.action_path }}/../../..";
    }

    bool JobDirectory(
      std::string_view value
    )
    {
      constexpr std::array names{
        "CMAKE_SOURCE_DIR", "CMAKE_CURRENT_SOURCE_DIR", "CMAKE_BINARY_DIR", "CMAKE_CURRENT_BINARY_DIR"
      };
      return std::ranges::any_of(names, [&](std::string_view name) {
        for (auto at = value.find(name); at != value.npos; at = value.find(name, at + 1)) {
          const auto end = at + name.size();
          if ((at == 0 || !IdentifierPart(value[at - 1])) && (end == value.size() || !IdentifierPart(value[end]))) {
            return true;
          }
        }
        return false;
      });
    }
  } // namespace

  void WorkflowCompositeFolders::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    for (const auto& file : tree.files) {
      if (file.kind != WorkflowKind::Action) {
        continue;
      }
      VisitWorkflowSteps(file, [&](const WorkflowStep& step) {
        bool there = step.workingDirectory && ActionRoot(step.workingDirectory->text);
        VisitWorkflowCommands(step, [&](std::span<const Word> words) {
          const auto call = WorkflowArgument(words.front());
          const auto program = call.substr(call.find_last_of("/\\") + 1);
          if (program == "cd" && words.size() > 1) {
            there = ActionRoot(WorkflowArgument(words[1]));
          }
          if (program == "cmake" || program == "cmake.exe") {
            const auto script = std::ranges::find(words, "-P", &Word::text);
            if (script != words.end() && script + 1 != words.end()) {
              const auto path = WorkflowArgument(*(script + 1));
              if (!there || !(path.starts_with("cmake/") || path.starts_with(".github/"))) {
                faults.push_back(
                  {std::string(id),
                   file.path,
                   step.run->script.line,
                   {},
                   "it starts " + std::string(path) + " in the job's checkout",
                   "Change to the action checkout before starting CMake"}
                );
              }
            }
          }
          return false;
        });
      });
    }
    for (const auto& [path, commands] : tree.cmake) {
      if (!path.starts_with(".github/actions/") || !path.ends_with(".cmake")) {
        continue;
      }
      for (const Command& command : commands) {
        if (std::ranges::any_of(command.words, [](const Word& word) {
          return JobDirectory(word.text);
        })) {
          faults.push_back(
            {std::string(id),
             path,
             command.line,
             {},
             "it takes the folder in which it starts for the job's checkout",
             "Use GITHUB_WORKSPACE for the job checkout"}
          );
        }
      }
    }
  }
} // namespace architecture_check
