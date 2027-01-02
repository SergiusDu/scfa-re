// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Reads which file of the repository a job's command starts.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "start-before-checkout.h"

#include "../build/build-input.h"
#include "started-commands.h"

namespace architecture_check
{
  namespace
  {
    /**
     * The path in the repository, or nothing when the word names another place.
     */
    std::string InRepository(
      std::string_view word
    )
    {
      constexpr std::array folders{".github/", "android/", "cmake/", "tests/", "tools/"};
      constexpr std::array launchers{"scfa", "scfa.cmd", "build.ps1"};
      std::string path = Normal(std::string(word));
      const bool launcher = word.starts_with("./") && std::ranges::contains(launchers, path);
      const bool inFolder = std::ranges::any_of(folders, [&](const char* const folder) {
        return path.starts_with(folder);
      });
      return launcher || inFolder ? path : std::string();
    }

    /**
     * The file that the command starts: itself, the script of an interpreter, or the one behind -P or -File.
     */
    std::string StartedFile(
      std::span<const Word> words
    )
    {
      const auto call = WorkflowArgument(words.front());
      if (std::string own = InRepository(call); !own.empty()) {
        return own;
      }
      auto program = call.substr(call.find_last_of("/\\") + 1);
      if (program.ends_with(".exe")) {
        program.remove_suffix(4);
      }
      for (std::size_t i = 1; i + 1 < words.size(); ++i) {
        const auto option = WorkflowArgument(words[i]);
        if (option == "-P" || option == "-File") {
          return InRepository(WorkflowArgument(words[i + 1]));
        }
      }
      constexpr std::array interpreters{"bash", "sh", "zsh", "node", "python", "python3", "pwsh", "source", "."};
      if (std::ranges::contains(interpreters, program)) {
        for (const Word& word : words.subspan(1)) {
          if (const auto argument = WorkflowArgument(word); !argument.starts_with("-")) {
            return InRepository(argument);
          }
        }
      }
      return {};
    }
  } // namespace

  void WorkflowStartBeforeCheckout::Judge(
    const Facts& file,
    Faults& faults
  )
  {
    if (file.kind != WorkflowKind::Workflow) {
      return;
    }
    for (const WorkflowJob& job : file.jobs) {
      for (const WorkflowStep& step : job.steps) {
        if (step.uses && step.uses->text.starts_with("actions/checkout@")) {
          break;
        }
        const bool startedEarly = VisitWorkflowCommands(step, [&](std::span<const Word> words) {
          const std::string started = StartedFile(words);
          if (started.empty()) {
            return false;
          }
          faults.push_back(
            {std::string(id),
             file.path,
             step.run->script.line,
             {},
             "the job starts " + started + " before it has fetched the repository",
             "Put actions/checkout before this step"}
          );
          return true;
        });
        if (startedEarly) {
          break;
        }
      }
    }
  }
} // namespace architecture_check
