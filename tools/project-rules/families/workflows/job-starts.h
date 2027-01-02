// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Where a job starts, and what it may do there.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#conditions-of-workflows
#pragma once

#include "conditions.h"

namespace architecture_check
{
  /** The jobs that have to end before this one, those that they wait for themselves too. */
  std::vector<const WorkflowJob*> JobsBefore(const WorkflowFile& file, const WorkflowJob& job);

  /** Whether the condition of the job itself lets it start. */
  bool ItsConditionCanHold(const WorkflowJob& job, const WorkflowStart& start);

  /** Whether some run of this kind starts the job. GitHub leaves it out with any job before it, unless its condition
   * asks how they ended. */
  bool CanStart(const WorkflowFile& file, const WorkflowJob& job, const WorkflowStart& start);

  /** Whether each run of this kind starts the job and those before it. */
  bool AlwaysStarts(const WorkflowFile& file, const WorkflowJob& job, const WorkflowStart& start);

  struct WorkflowPrivilege
  {
    std::string what;
    int line;
  };

  /** The first thing of the job that a stranger's run must not get: a secret, an environment, a right to write, or
   * another workflow, which could be handed each of them. */
  std::optional<WorkflowPrivilege> PrivilegeOf(const WorkflowFile& file, const WorkflowJob& job);
} // namespace architecture_check
