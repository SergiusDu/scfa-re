// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Inputs shared by workflow rules and their samples.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "places.h"
#include "../../facts/kept-in-github-cache.h"
#include "../../facts/workflow-starts.h"
#include "../../facts/workflow-document.h"

#include <map>
#include <set>
#include <span>

namespace architecture_check
{
  struct WorkflowSource
  {
    std::string_view path;
    std::string_view text;
  };

  struct WorkflowSample
  {
    std::string_view path{};
    std::string_view yaml{};
    std::span<const WorkflowSource> additional{};
  };

  struct SourceOpens
  {
    std::vector<std::string> opened;
    bool unread = false;
  };

  struct WorkflowTree
  {
    using Scope = TreeScope;

    std::span<const WorkflowFile> files;
    const std::map<std::string, Commands>& cmake;
    std::vector<WorkflowCacheStoreRow> cacheStores{};
    std::span<const Command> compiledProducer{};
    std::span<const Command> compiledConsumer{};
    std::span<const std::string> cacheLineEndings{};
    WorkflowEntrySources entrySources{};
    std::optional<WorkflowCondition> checkCondition{}; ///< who may start a check, from its one place
    ForkGuide forkGuide{};
    std::map<std::string, SourceOpens, std::less<>> opens{};
    std::set<std::string> names{};

    WorkflowTree WithEntrySources(
      WorkflowEntrySources sources
    ) &&
    {
      entrySources = std::move(sources);
      return std::move(*this);
    }

    WorkflowTree WithSourceOpens(
      std::map<std::string, SourceOpens, std::less<>> facts,
      std::set<std::string> paths
    ) &&
    {
      opens = std::move(facts);
      names = std::move(paths);
      return std::move(*this);
    }
  };
} // namespace architecture_check
