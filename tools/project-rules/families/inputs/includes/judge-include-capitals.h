// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The entry of the rule for the letters of an include.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#letters-of-an-include
#pragma once

#include "../../../facts/commands.h"
#include "../../../facts/source-tree.h"
#include "../../includes/include-capitals-policy.h"

namespace architecture_check
{
  void JudgeIncludeCapitals(const Tree& tree, std::span<const Command> rows, Faults& faults);
} // namespace architecture_check
