// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Follows a pull request to the commands of that workflow, and their result back to it.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "check-guard.h"

#include "started-commands.h"
#include "job-starts.h"

namespace architecture_check
{
  namespace
  {
    /** A job of the part, how the workflow starts it, and what it has to run. */
    struct GuardJob
    {
      std::string_view name;
      std::string_view start;
      std::array<std::string_view, 3> runs;
    };
    constexpr std::array<GuardJob, 2> kJobs{
      {{"files",
        "./scfa check check-files --job files",
        {"cmake -P cmake/launch/check-rules.cmake",
         "cmake -P cmake/launch/check-files.cmake",
         "cmake -DPROVE=ON -P cmake/launch/check-files.cmake"}},
       {"rules",
        "./scfa check check-files --job rules",
        {"ctest --test-dir ${SCFA_CHECK_BUILD} --output-on-failure --no-tests=error --parallel ${SCFA_CHECK_JOBS} "
         "--timeout 1000000000 -LE ^Engine$"}}}
    };

    std::set<std::string> RunsOf(
      const Commands& part,
      std::string_view job
    )
    {
      std::set<std::string> runs;
      bool inside = false;
      for (const auto& command : part) {
        if (command.function != "scfa_run_check_recipe") {
          continue;
        }
        if (command.name == "scfa_check_job") {
          inside = command.At(0) == job;
        } else if (inside && command.name == "scfa_check_run") {
          runs.insert(Line(command));
        }
      }
      return runs;
    }

    /** Whether the step runs this command and nothing beside it, so that its status is the step's. */
    bool IsAlone(
      const WorkflowStep& step,
      std::string_view command
    )
    {
      if (!step.run || step.run->commands.size() != 1 || Line(step.run->commands.front()) != command) {
        return false;
      }
      const std::string_view script = step.run->script.text;
      const auto lines = script.substr(0, script.find_last_not_of(" \t\r\n") + 1);
      return lines.find_first_of(";|&\n") == lines.npos;
    }

    bool SaysYes(
      const std::optional<WorkflowScalar>& setting
    )
    {
      return setting && setting->text != "false";
    }

    /** The shell of the step when it is none of GitHub's own, whose words stop at the first command that fails. */
    const WorkflowScalar* OtherShell(
      const WorkflowFile& file,
      const WorkflowJob& job,
      const WorkflowStep& step
    )
    {
      for (const auto* shell : {&step.shell, &job.shell, &file.shell}) {
        if (*shell) {
          return (*shell)->text == "bash" || (*shell)->text == "sh" ? nullptr : &**shell;
        }
      }
      return nullptr;
    }

    struct Found
    {
      int line;
      std::string words;
    };

    std::vector<Found> WaysPast(
      const WorkflowFile& file,
      const WorkflowJob& job,
      const WorkflowStep& step
    )
    {
      constexpr WorkflowStart start{.here = true, .event = "pull_request", .allWell = true};
      std::vector<Found> ways;
      if (const auto* trigger = TriggerOf(file, start.event); !trigger) {
        ways.push_back({1, "no pull request starts it"});
      } else {
        for (const auto& setting : trigger->settings) {
          ways.push_back({setting.line, "`" + setting.text + "` keeps pull requests from it"});
        }
      }
      if (!AlwaysStarts(file, job, start)) {
        ways.push_back(
          {job.condition ? job.condition->words.line : job.id.line, "the job `" + job.id.text + "` can be left out"}
        );
      }
      if (step.condition && ResultOf(step.condition->expression, start).canFail) {
        ways.push_back({step.condition->words.line, "the step can be left out"});
      }
      for (const auto* setting : {&job.continueOnError, &step.continueOnError}) {
        if (SaysYes(*setting)) {
          ways.push_back({(*setting)->line, "`continue-on-error` hides that it failed"});
        }
      }
      if (const auto* shell = OtherShell(file, job, step)) {
        ways.push_back({shell->line, "the shell `" + shell->text + "` can hide that it failed"});
      }
      return ways;
    }
  } // namespace

  void WorkflowCheckGuard::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    const auto tell = [&](std::string_view file, int line, std::string found) {
      faults.push_back(
        {std::string(id),
         std::string(file),
         line,
         {},
         std::move(found),
         "CONTRIBUTING.md, \"How to connect a check\", says how to change this rule on purpose"}
      );
    };
    const auto commands = tree.cmake.find(part);
    std::set<std::string> told;
    for (const auto& guard : kJobs) {
      const auto runs = commands == tree.cmake.end() ? std::set<std::string>{} : RunsOf(commands->second, guard.name);
      for (const auto& run : guard.runs) {
        if (!run.empty() && !runs.contains(std::string(run))) {
          tell(part, 1, "the job `" + std::string(guard.name) + "` no longer runs " + std::string(run));
        }
      }
      bool started = false;
      for (const auto& file : tree.files) {
        for (const auto& job : file.jobs) {
          for (const auto& step : job.steps) {
            if (started || !IsAlone(step, guard.start)) {
              continue;
            }
            started = true;
            for (auto& way : WaysPast(file, job, step)) {
              // Both jobs of one workflow are started alike.
              if (told.insert(file.path + way.words).second) {
                tell(file.path, way.line, std::move(way.words));
              }
            }
          }
        }
      }
      if (!started) {
        tell(path, 1, "no workflow runs `" + std::string(guard.start) + "` alone in a step");
      }
    }
  }
} // namespace architecture_check
