// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// The two files that say who may start a workflow: the condition for the workflows, the list for contributors.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#conditions-of-workflows
#pragma once

#include "workflow-document.h"

namespace architecture_check
{
  struct ForkGuide
  {
    int line = 1; ///< of its heading
    /** The workflow that each row of the list names. The text is empty for a row that is not `**name**: reason`. */
    std::vector<WorkflowScalar> rows{};
  };
} // namespace architecture_check
