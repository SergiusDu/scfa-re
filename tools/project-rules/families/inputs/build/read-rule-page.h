// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads and writes the stable, reviewable rule page.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../../../facts/rule-page.h"

#include <iosfwd>

namespace architecture_check
{
  RulePage ReadRulePage(std::istream& input);
  std::string PrintRulePage(const RulePage& page);
} // namespace architecture_check
