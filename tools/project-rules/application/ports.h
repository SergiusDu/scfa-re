// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The snapshot, store and report operations used by the check.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../facts/source-tree.h"

namespace architecture_check
{
  struct PassReport
  {
    std::string verdict;
    std::string owners;
    std::string page;
    int status = 0;
  };

  struct Snapshot
  {
    std::function<Tree()> read;
  };

  struct Store
  {
    std::function<const PassReport*()> recall;
    std::function<void()> loadFacts;
    std::function<void(const Tree&, PassReport)> publish;
  };

  struct Report
  {
    std::function<int(const PassReport&)> verdict;
    std::function<int(const Tree&)> page;
  };

  struct CheckRun
  {
    bool pageOnly;
    Snapshot snapshot;
    Store store;
    Report report;
    std::function<PassReport(const Tree&)> evaluate;
  };

  int Run(const CheckRun& check);
} // namespace architecture_check
