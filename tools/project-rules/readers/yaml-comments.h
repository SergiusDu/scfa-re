// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Reads YAML comments outside scalar values with the parser's source positions.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "../facts/workflow-document.h"
#include "yaml-tree.h"

namespace architecture_check
{
  std::vector<WorkflowComment> ReadWorkflowComments(const yaml::Document& yaml, std::string_view text);
}
