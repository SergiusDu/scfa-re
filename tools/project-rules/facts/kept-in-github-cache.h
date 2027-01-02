// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// The declared writers, sizes and replacement of what the workflows keep in GitHub's cache.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include <optional>
#include <string>
#include <vector>

namespace architecture_check
{
  struct WorkflowCacheStore
  {
    std::string prefix;
    std::vector<std::string> writers; ///< names of files in .github/workflows
    int megabytes;                    ///< of all its entries together
    bool replaced;                    ///< a newer entry takes the place of an older one
    std::optional<int> twice;         ///< megabytes that lie there twice at the most, new beside old

    /** How much room the new entries take before the old ones go. */
    [[nodiscard]] int RoomForNew() const
    {
      return replaced ? twice.value_or(megabytes) : 0;
    }
  };

  struct WorkflowCacheStoreRow
  {
    int line;
    std::string text;
    std::optional<WorkflowCacheStore> store;
  };
} // namespace architecture_check
