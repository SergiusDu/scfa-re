// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Runs the configured build, workflow and document rules on one snapshot.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#pragma once

#include "../../build/facts.h"
#include "../documents/judge-documents.h"
#include "../workflows/judge-workflows.h"

namespace architecture_check
{
  enum class FileFacts : std::size_t
  {
    Build,
    Cpp,
    Workflow,
    Document,
    Count
  };

  struct FamilyInputs
  {
    BuildInput::CommandReader commands{};
    CheckReader checks{};
    WorkflowReaders workflows{};
    DocumentReaders documents{};
    std::function<void()> begin{};
    std::function<void(std::map<std::string, Commands>&)> keepCommands{};
    std::function<void(std::string_view, FileFacts, const std::function<void(Faults&)>&, Faults&)> judge{};
  };

  Verdict JudgeUsing(const Tree& tree, const std::string& today, const FamilyInputs& stored);
} // namespace architecture_check
