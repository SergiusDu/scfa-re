// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// What a condition of a workflow comes to, whatever its words are.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#conditions-of-workflows
#pragma once

#include "../../facts/workflow-document.h"

#include <functional>

namespace architecture_check
{
  /** The repository whose own runs have its rights and secrets. Every other one is a fork. */
  inline constexpr std::string_view kThisRepository = "Draiget/scfa-re";

  /** A run of a workflow: where, and for which event. */
  struct WorkflowStart
  {
    bool here;
    std::string_view event{}; ///< any when it is empty
    bool otherEvent = false;  ///< by any event but `event`
    bool allWell = false;     ///< nothing before it failed, was cancelled or left out
  };

  struct ConditionResult
  {
    bool canHold;
    bool canFail;
  };

  /**
   * Tries each value that the condition can tell apart. The start fixes the repository and the event; everything else
   * that the condition asks, such as the result of another job, may be anything.
   *
   * @return both true as well when the condition asks too much to try it all, so that no rule takes it for safe.
   */
  ConditionResult ResultOf(const WorkflowExpression& condition, const WorkflowStart& start);

  /** Whether both runs get the same answer to everything else that the condition asks. */
  bool AnswersAlike(const WorkflowExpression& condition, const WorkflowStart& one, const WorkflowStart& other);

  /** Whether the condition holds only where `question`, a part of it, holds. */
  bool Requires(const WorkflowExpression& condition, const std::function<bool(const WorkflowExpression&)>& question);

  /** Whether `call` asks how the jobs or steps before ended. Without such a call GitHub adds `success()` by itself. */
  bool IsStatusCall(const WorkflowExpression& call);
} // namespace architecture_check
