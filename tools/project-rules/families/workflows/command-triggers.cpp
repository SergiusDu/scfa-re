// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks event path coverage and the job that types the command on each system.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "command-triggers.h"

#include "started-commands.h"
#include "paths.h"
#include "runners.h"

#include <ranges>

namespace architecture_check
{
  namespace
  {
    bool TypesCommand(
      const WorkflowJob& job
    )
    {
      return std::ranges::any_of(job.steps, [](const WorkflowStep& step) {
        return VisitWorkflowCommands(step, [](std::span<const Word> words) {
          return IsScfaCheck(words) && words.size() >= 5 && WorkflowArgument(words[2]) == "command" &&
            WorkflowArgument(words[3]) == "--job" && WorkflowArgument(words[4]) == "typed";
        });
      });
    }

    bool RunsOn(
      const WorkflowJob& job,
      std::string_view system
    )
    {
      bool found = false;
      VisitWorkflowRunnerLabels(job, [&](const WorkflowScalar& runner) {
        found |= runner.text.starts_with(system);
      });
      return found;
    }
  } // namespace

  void WorkflowCommandTriggers::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    const auto fault = [&](std::string_view path, int line, std::string found) {
      faults.push_back(
        {std::string(id), std::string(path), line, {}, std::move(found), "Keep the command checks reachable"}
      );
    };
    for (const auto& file : tree.files) {
      for (const auto& event : file.triggers) {
        if (!event.paths && !event.pathsIgnore) {
          continue;
        }
        for (const bool windows : {false, true}) {
          const auto entry = windows ? "scfa.cmd" : "scfa";
          if (WorkflowFilterReaches(event, entry)) {
            continue;
          }
          const bool checksLaunch = std::ranges::any_of(tree.entrySources.launchers, [&](const std::string& path) {
            return (path.ends_with(".cmd") == windows) && WorkflowFilterReaches(event, path);
          });
          if (checksLaunch) {
            fault(
              file.path,
              event.paths ? event.paths->line : event.pathsIgnore->line,
              std::string("it starts for launch/ and not for ") + entry
            );
          }
        }
      }
    }
    const auto file = std::ranges::find(tree.files, typed, &WorkflowFile::path);
    if (file == tree.files.end()) {
      fault(typed, 1, "it lost its start for each pull request");
      return;
    }
    const auto* pull = TriggerOf(*file, "pull_request");
    if (!pull) {
      fault(typed, 1, "it lost its start for each pull request");
    } else if (!pull->settings.empty()) {
      const auto& setting = pull->settings.front();
      fault(typed, setting.line, "it starts for some pull requests only: `" + setting.text + "`");
    }
    auto jobs = file->jobs | std::views::filter(TypesCommand);
    if (jobs.empty()) {
      fault(typed, 1, "it lost scfa check command --job typed");
    }
    for (const std::string_view system : {"ubuntu-", "xcode-", "windows-"}) {
      if (!std::ranges::any_of(jobs, [&](const WorkflowJob& job) {
        return RunsOn(job, system);
      })) {
        fault(typed, 1, "it lost " + std::string(system));
      }
    }
  }
} // namespace architecture_check
