// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks the log steps and script lint workflow.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "policy.h"

#include "started-commands.h"
#include "conditions.h"

namespace architecture_check
{
  namespace
  {
    bool AsksForLogs(
      const WorkflowStep& step
    )
    {
      return step.condition && Requires(step.condition->expression, [](const WorkflowExpression& part) {
        return Spelled(part) == "(hashfiles('tmp/logs/*.log') != '')";
      });
    }

    std::optional<int> LogPath(
      const WorkflowStep& step
    )
    {
      if (step.run && step.run->script.text.contains("tmp/logs/")) {
        return step.run->script.line;
      }
      for (const auto* values : {&step.inputs, &step.env}) {
        if (*values) {
          for (const auto& [name, value] : (*values)->value) {
            if (value.text.contains("tmp/logs/")) {
              return value.line;
            }
          }
        }
      }
      return std::nullopt;
    }
  } // namespace

  void LogsGuard::Judge(
    const Facts& file,
    Faults& faults
  )
  {
    for (const auto& job : file.jobs) {
      for (const auto& step : job.steps) {
        if (const auto line = LogPath(step); line && !AsksForLogs(step)) {
          faults.push_back(
            {std::string(id),
             file.path,
             *line,
             {},
             "a step reads tmp/logs, and nothing asks whether it is there",
             "Guard the step with hashFiles('tmp/logs/*.log') != ''"}
          );
        }
      }
    }
  }

  void ScriptLintWorkflow::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    const auto workflow = std::ranges::find(tree.files, kScriptLintWorkflow, &WorkflowFile::path);
    const auto fault = [&](int line, std::string found, const char* next) {
      faults.push_back({std::string(id), std::string(kScriptLintWorkflow), line, {}, std::move(found), next});
    };
    if (workflow == tree.files.end()) {
      fault(1, "the script lint workflow is missing", "Keep the workflow that calls scfa check");
      return;
    }
    for (const auto& trigger : workflow->triggers) {
      for (const auto* filter : {&trigger.paths, &trigger.pathsIgnore}) {
        if (*filter) {
          fault(
            (*filter)->line,
            "a path filter is a second list of the files that linters look at",
            "Leave it out and let scfa check --kinds select the files. "
            "See docs/rules/every-fact-has-one-source-of-truth.md"
          );
        }
      }
    }
    for (const std::string_view part : {"--kinds", "script-lint"}) {
      const bool called = std::ranges::any_of(workflow->jobs, [&](const WorkflowJob& job) {
        return std::ranges::any_of(job.steps, [&](const WorkflowStep& step) {
          return VisitWorkflowCommands(step, [&](std::span<const Word> words) {
            return IsScfaCheck(words) && WorkflowArgument(words[2]) == part;
          });
        });
      });
      if (!called) {
        fault(1, "does not run scfa check " + std::string(part), "Run the command from the workflow");
      }
    }
  }
} // namespace architecture_check
