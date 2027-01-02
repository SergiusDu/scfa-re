// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads what a source uses of other files and of the native input.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#modules-of-the-game
#pragma once

#include "../facts/source-uses.h"

#include <string_view>

namespace architecture_check
{
  /** @param file its path from the root: it says which of its uses matter. */
  SourceUses ReadSourceUses(std::string_view file, std::string_view text);
} // namespace architecture_check
