// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Reads GitHub Actions YAML without filesystem or process access.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../facts/workflow-document.h"
#include "read-build-text.h"

#include <expected>

namespace architecture_check
{
  inline constexpr std::string_view kWorkflowSyntax = "workflow-yaml";

  std::expected<WorkflowFile, Fault> ReadWorkflow(std::string_view path, std::string_view bytes, WorkflowKind kind);
  WorkflowRun ReadWorkflowRun(std::string_view path, WorkflowScalar script);
} // namespace architecture_check
