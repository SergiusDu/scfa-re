// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The owned targets and their resolved dependencies, after CMake generation.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
#pragma once

#include "../core/rule.h"

#include <map>
#include <set>

namespace architecture_check
{
  struct TargetLayer
  {
    int rank;
    std::string number;
  };

  using TargetLayers = std::map<std::string, TargetLayer, std::less<>>;

  struct TargetReply
  {
    using Scope = TreeScope;
    TargetLayers layers;
    std::set<std::pair<std::string, std::string>> edges;
  };
} // namespace architecture_check
