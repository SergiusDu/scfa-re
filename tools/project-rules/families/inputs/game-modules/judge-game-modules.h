// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Gives the rules on the modules of the game the uses of each source and the rows of the settings.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#modules-of-the-game
#pragma once

#include "../../../facts/check-inventory.h"
#include "../../../facts/source-tree.h"
#include "../../game-modules/game-module-rules.h"

#include <map>

namespace architecture_check
{
  /** Adds to <verdict> the faults, and one line for each rule whose module is not there yet. */
  void JudgeGameModules(const Tree& tree, const std::map<std::string, Commands>& commands, Verdict& verdict);
} // namespace architecture_check
