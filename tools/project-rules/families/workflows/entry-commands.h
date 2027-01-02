// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks workflow calls of the project's command against its CMake declarations.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "../../core/evaluation.h"
#include "inputs.h"

namespace architecture_check
{
  struct WorkflowCommandNames
  {
    using Facts = WorkflowTree;
    static constexpr std::string_view id = "workflow-command-names";
#include "samples/entry-command-samples.inc"

    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
