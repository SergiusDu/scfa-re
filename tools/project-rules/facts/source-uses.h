// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// All that is kept of a source which no file rule reads: one read of its text gives both.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#modules-of-the-game
#pragma once

#include "capital-includes.h"
#include "game-module-uses.h"

namespace architecture_check
{
  struct SourceUses
  {
    CapitalIncludes capitals;
    GameModuleUses modules;
  };
} // namespace architecture_check
