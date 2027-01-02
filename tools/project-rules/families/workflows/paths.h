// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Answers whether one changed path reaches a workflow trigger.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "../../facts/workflow-document.h"

namespace architecture_check
{
  bool WorkflowFilterReaches(const WorkflowTrigger& trigger, std::string_view path);
} // namespace architecture_check
