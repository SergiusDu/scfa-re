// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Reads who may start a workflow out of the two files that say it.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#conditions-of-workflows
#pragma once

#include "../../../facts/workflow-starts.h"

#include <span>

namespace architecture_check
{
  /** What `scfa_check_condition` answers. Nothing unless it does so once, with one condition. */
  std::optional<WorkflowCondition> ReadCheckCondition(std::span<const Command> commands);

  /** The list of workflows that a contributor cannot start in a fork. Code blocks and comments of the page do not
   * count. */
  ForkGuide ReadForkGuide(std::string_view page);
} // namespace architecture_check
