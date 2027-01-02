// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Walks the effective step order of each workflow job.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "tool-order.h"

#include "../build/build-input.h"
#include "started-commands.h"

namespace architecture_check
{
  void WorkflowToolOrder::Judge(
    const Facts& file,
    Faults& faults
  )
  {
    if (file.kind != WorkflowKind::Workflow)
      return;
    constexpr std::array installers{
      ".github/actions/tools",
      ".github/actions/python",
      ".github/actions/windows-build",
      ".github/actions/android-build"
    };
    constexpr std::array tools{
      "scfa", "scfa.cmd", "cmake", "ctest", "cpack", "ninja", "ccache", "python", "python3", "pip", "pip3"
    };
    for (const WorkflowJob& job : file.jobs) {
      bool installed = false;
      for (const WorkflowStep& step : job.steps) {
        if (std::ranges::contains(installers, LocalWorkflowAction(step))) {
          installed = true;
          break;
        }
        const bool calledEarly = VisitWorkflowCommands(step, [&](std::span<const Word> words) {
          const auto call = WorkflowArgument(words.front());
          auto program = call.substr(call.find_last_of("/\\") + 1);
          if (program.ends_with(".exe"))
            program.remove_suffix(4);
          const bool shell = program == "bash" || program == "sh" || program == "zsh";
          const auto script = shell && words.size() > 1 ? WorkflowArgument(words[1]) : call;
          if (script.ends_with("toolchain.sh") && Normal(std::string(script)) == "tools/linux/toolchain.sh") {
            installed = true;
            return true;
          }
          if (std::ranges::contains(tools, program)) {
            faults.push_back(
              {std::string(id),
               file.path,
               step.run->script.line,
               {},
               "it calls " + std::string(program) + " before installing it",
               "Install the tools in this job before it calls them"}
            );
            return true;
          }
          return false;
        });
        if (calledEarly || installed)
          break;
      }
    }
  }
} // namespace architecture_check
