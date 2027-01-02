// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// GitHub Actions workflow and composite action facts.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../core/rule.h"
#include "commands.h"
#include "expression.h"

#include <algorithm>
#include <optional>
#include <set>

namespace architecture_check
{
  template <class Value>
  struct WorkflowField
  {
    Value value;
    int line; ///< where the field occurs, including at an alias
  };

  struct WorkflowScalar
  {
    std::string text;
    int line;       ///< where the field or list item occurs
    int sourceLine; ///< where its scalar comes from
    char quote = 0; ///< explicit single or double quote on the scalar
  };

  using WorkflowList = WorkflowField<std::vector<WorkflowScalar>>;
  using WorkflowMap = WorkflowField<std::map<std::string, WorkflowScalar, std::less<>>>;

  struct WorkflowCondition
  {
    WorkflowScalar words;
    WorkflowExpression expression;
  };

  /** A `${{ }}` somewhere in a value, also in a block of text, where `#` begins no comment for GitHub. */
  struct WorkflowExpressionUse
  {
    std::string field; ///< the nearest key above the value
    int line;          ///< where that value occurs
    bool whole;        ///< the value is this expression and nothing else
    WorkflowExpression expression;
  };
  using WorkflowExpressionUses = std::vector<WorkflowExpressionUse>;

  struct WorkflowTrigger
  {
    WorkflowScalar event;
    std::optional<WorkflowList> paths{};
    std::optional<WorkflowList> pathsIgnore{};
    std::optional<WorkflowMap> defaults{};
    std::vector<WorkflowScalar> settings{};  ///< the name of each thing that is said of the event
    std::optional<WorkflowList> workflows{}; ///< of `workflow_run`, by the names that they give themselves
  };

  struct WorkflowPermissions
  {
    int line;
    std::optional<WorkflowScalar> all{};
    std::optional<WorkflowMap> scopes{};
  };

  struct WorkflowRunner
  {
    int line;
    std::optional<WorkflowScalar> group{};
    std::optional<WorkflowList> labels{};
  };

  struct WorkflowContainer
  {
    int line;
    std::optional<WorkflowScalar> image{};
    std::optional<WorkflowMap> credentials{};
    std::optional<WorkflowMap> env{};
    std::optional<WorkflowList> ports{};
    std::optional<WorkflowList> volumes{};
    std::optional<WorkflowScalar> options{};
  };

  struct WorkflowComment
  {
    std::string text;
    int line;
    bool standalone;
  };

  struct WorkflowRun
  {
    WorkflowScalar script;
    Commands commands;          ///< positions within the decoded script
    std::size_t invocation = 0; ///< command position in the enclosing shell
    std::vector<WorkflowRun> subshells{};
    std::vector<WorkflowComment> comments{};
  };

  struct WorkflowEntrySources
  {
    std::map<std::string, WorkflowRun, std::less<>> scripts;
    std::set<std::string, std::less<>> launchers;
    std::set<std::string, std::less<>> scriptPaths;
  };

  inline bool WorkflowScriptPath(
    std::string_view path
  )
  {
    return path.ends_with(".cmake") || path.ends_with(".sh") || path.ends_with(".ps1");
  }

  struct WorkflowStep
  {
    int line;
    std::optional<WorkflowScalar> name{};
    std::optional<WorkflowCondition> condition{};
    std::optional<WorkflowScalar> uses{};
    std::optional<WorkflowMap> inputs{};
    std::optional<WorkflowMap> env{};
    std::optional<WorkflowRun> run{};
    std::optional<WorkflowScalar> shell{};
    std::optional<WorkflowScalar> workingDirectory{};
    std::optional<WorkflowScalar> continueOnError{};
  };

  inline const WorkflowScalar* StepInput(
    const WorkflowStep& step,
    std::string_view name
  )
  {
    if (!step.inputs) {
      return nullptr;
    }
    const auto found = step.inputs->value.find(name);
    return found == step.inputs->value.end() ? nullptr : &found->second;
  }

  inline std::string_view LocalWorkflowAction(
    const WorkflowStep& step
  )
  {
    if (step.uses && (step.uses->text.starts_with("$/") || step.uses->text.starts_with("./"))) {
      return std::string_view(step.uses->text).substr(2);
    }
    return {};
  }

  struct WorkflowJob
  {
    WorkflowScalar id;
    std::optional<WorkflowScalar> cacheMode{};
    std::optional<WorkflowList> needs{};
    std::optional<WorkflowCondition> condition{};
    std::optional<WorkflowPermissions> permissions{};
    std::optional<WorkflowRunner> runner{};
    std::optional<WorkflowContainer> container{};
    std::optional<WorkflowScalar> uses{};
    std::vector<WorkflowStep> steps{};
    std::optional<WorkflowMap> env{};
    std::map<std::string, WorkflowList, std::less<>> matrix{};
    std::vector<WorkflowMap> matrixIncludes{};
    std::vector<WorkflowContainer> services{};
    std::optional<WorkflowScalar> environment{}; ///< its name
    std::optional<WorkflowScalar> continueOnError{};
    std::optional<WorkflowScalar> shell{}; ///< the default of its steps
    WorkflowExpressionUses expressions{};  ///< each in the job, those of its steps too
  };

  enum class WorkflowKind
  {
    Workflow,
    Action
  };

  struct WorkflowFile
  {
    using Scope = FileScope;

    std::string path;
    WorkflowKind kind;
    std::optional<WorkflowScalar> name{};
    std::optional<WorkflowScalar> cacheMode{};
    std::optional<WorkflowPermissions> permissions{};
    std::vector<WorkflowTrigger> triggers{};
    std::vector<WorkflowJob> jobs{};
    std::vector<WorkflowStep> steps{}; ///< composite action steps
    std::optional<WorkflowMap> env{};
    std::vector<WorkflowComment> comments{};
    std::optional<WorkflowMap> defaults{};
    std::optional<WorkflowScalar> actionImage{};
    std::optional<WorkflowScalar> shell{}; ///< the default of all steps
    WorkflowExpressionUses expressions{};  ///< each outside of the jobs
  };

  inline const WorkflowTrigger* TriggerOf(
    const WorkflowFile& file,
    std::string_view event
  )
  {
    const auto found = std::ranges::find(file.triggers, event, [](const WorkflowTrigger& trigger) {
      return std::string_view(trigger.event.text);
    });
    return found == file.triggers.end() ? nullptr : &*found;
  }

  void VisitWorkflowSteps(
    const WorkflowFile& file,
    const auto& visit
  )
  {
    std::ranges::for_each(file.steps, visit);
    for (const auto& job : file.jobs) {
      std::ranges::for_each(job.steps, visit);
    }
  }

  void VisitShellCommentGroups(
    const WorkflowRun& run,
    const auto& visit
  )
  {
    visit(run.comments);
    for (const auto& child : run.subshells) {
      VisitShellCommentGroups(child, visit);
    }
  }

  void VisitWorkflowCommentGroups(
    const WorkflowFile& file,
    const auto& visit
  )
  {
    visit(file.comments);
    VisitWorkflowSteps(file, [&](const WorkflowStep& step) {
      if (step.run) {
        VisitShellCommentGroups(*step.run, visit);
      }
    });
  }
} // namespace architecture_check
