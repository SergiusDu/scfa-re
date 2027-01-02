// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Follows a job's condition, the jobs it waits for, its rights and its secrets.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#conditions-of-workflows

#include "job-starts.h"

namespace architecture_check
{
  namespace
  {
    bool AsksHowJobsEnded(
      const WorkflowJob& job
    )
    {
      bool asks = false;
      if (job.condition) {
        VisitExpression(job.condition->expression, [&](const WorkflowExpression& part) {
          asks |= IsStatusCall(part);
        });
      }
      return asks;
    }

    bool ItsConditionCanFail(
      const WorkflowJob& job,
      const WorkflowStart& start
    )
    {
      return job.condition && ResultOf(job.condition->expression, start).canFail;
    }

    std::optional<WorkflowPrivilege> SecretIn(
      const WorkflowExpressionUses& uses
    )
    {
      for (const auto& use : uses) {
        std::string secret;
        VisitExpression(use.expression, [&](const WorkflowExpression& part) {
          if (secret.empty() && IsOf(part, "secrets")) {
            secret = part.text;
          }
        });
        if (!secret.empty()) {
          return WorkflowPrivilege{"a secret, `" + secret + "`", use.line};
        }
      }
      return std::nullopt;
    }

    std::optional<WorkflowPrivilege> RightToWrite(
      const WorkflowPermissions& rights
    )
    {
      if (rights.all && rights.all->text != "read-all") {
        return WorkflowPrivilege{"a right to write, `" + rights.all->text + "`", rights.all->line};
      }
      if (rights.scopes) {
        for (const auto& [scope, right] : rights.scopes->value) {
          if (right.text != "read" && right.text != "none") {
            return WorkflowPrivilege{"a right to write, `" + scope + ": " + right.text + "`", right.line};
          }
        }
      }
      return std::nullopt;
    }
  } // namespace

  std::vector<const WorkflowJob*> JobsBefore(
    const WorkflowFile& file,
    const WorkflowJob& job
  )
  {
    std::vector<const WorkflowJob*> before;
    const auto add = [&](const WorkflowJob& waiting) {
      if (!waiting.needs) {
        return;
      }
      for (const auto& name : waiting.needs->value) {
        const auto found = std::ranges::find(file.jobs, AsciiLower(name.text), [](const WorkflowJob& other) {
          return AsciiLower(other.id.text);
        });
        if (found != file.jobs.end() && !std::ranges::contains(before, &*found)) {
          before.push_back(&*found);
        }
      }
    };
    add(job);
    for (std::size_t at = 0; at < before.size(); ++at) {
      add(*before[at]);
    }
    return before;
  }

  bool ItsConditionCanHold(
    const WorkflowJob& job,
    const WorkflowStart& start
  )
  {
    return !job.condition || ResultOf(job.condition->expression, start).canHold;
  }

  bool CanStart(
    const WorkflowFile& file,
    const WorkflowJob& job,
    const WorkflowStart& start
  )
  {
    return ItsConditionCanHold(job, start) &&
      (AsksHowJobsEnded(job) || std::ranges::all_of(JobsBefore(file, job), [&](const WorkflowJob* before) {
      return ItsConditionCanHold(*before, start);
    }));
  }

  bool AlwaysStarts(
    const WorkflowFile& file,
    const WorkflowJob& job,
    const WorkflowStart& start
  )
  {
    return !ItsConditionCanFail(job, start) &&
      std::ranges::none_of(JobsBefore(file, job), [&](const WorkflowJob* before) {
      return ItsConditionCanFail(*before, start);
    });
  }

  std::optional<WorkflowPrivilege> PrivilegeOf(
    const WorkflowFile& file,
    const WorkflowJob& job
  )
  {
    if (job.uses) {
      return WorkflowPrivilege{"what the workflow `" + job.uses->text + "` is given", job.uses->line};
    }
    if (job.environment) {
      return WorkflowPrivilege{"the environment `" + job.environment->text + "`", job.environment->line};
    }
    for (const auto* uses : {&job.expressions, &file.expressions}) {
      if (auto secret = SecretIn(*uses)) {
        return secret;
      }
    }
    const auto& rights = job.permissions ? job.permissions : file.permissions;
    if (!rights) {
      return WorkflowPrivilege{"the rights of the repository's settings, as nothing names them", job.id.line};
    }
    return RightToWrite(*rights);
  }
} // namespace architecture_check
