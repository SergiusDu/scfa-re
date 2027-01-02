// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Reads the workflow cache inventory rows.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "../facts/commands.h"
#include "../facts/kept-in-github-cache.h"

#include <span>
#include <string_view>
#include <vector>

namespace architecture_check
{
  std::vector<WorkflowCacheStoreRow> ReadCacheStores(std::span<const Command> commands);
  std::vector<std::string> ReadCacheLineEndings(std::string_view text);
} // namespace architecture_check
