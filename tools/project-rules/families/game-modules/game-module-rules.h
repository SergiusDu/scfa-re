// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The rules on the modules of the game, and which of them have nothing to judge yet.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#modules-of-the-game
#pragma once

#include "native-input-owner.h"
#include "shared-input-includes.h"
#include "telemetry-includes.h"

namespace architecture_check
{
  using GameModuleRules =
    RuleList<TreeRule<SharedInputIncludes>, TreeRule<NativeInputOwner>, TreeRule<TelemetryIncludes>>;

  /** One line for each rule whose module is not in this checkout. The rule stays registered, and its samples run. */
  std::vector<std::string> UnjudgedGameModules(const std::set<std::string>& names);
} // namespace architecture_check
