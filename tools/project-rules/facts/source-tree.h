// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The inventory that the check evaluates.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "capital-includes.h"
#include "game-module-uses.h"

#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>

namespace architecture_check
{
  using Texts = std::map<std::string, std::string>;
  using ReferenceReader = std::function<std::optional<std::string>(const std::string&)>;

  /** The paths, links and selected texts of one snapshot. */
  struct Tree
  {
    std::set<std::string> names; ///< of all files, by their path from the root
    std::set<std::string> links; ///< those of them that are links
    Texts texts;                 ///< of those selected by the rules
    ReferenceReader readReferenced = {};
    std::map<std::string, CapitalIncludes> capitalIncludes{}; ///< of the C++ sources that have any
    std::map<std::string, GameModuleUses> gameModuleUses{};   ///< of the C++ sources that have any
  };

} // namespace architecture_check
