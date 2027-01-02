// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Joins the registered rule types and their rows into the rule page.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../facts/check-inventory.h"
#include "../facts/rule-page.h"

#include <filesystem>
#include <iosfwd>

namespace architecture_check
{
  std::string DescribeRulePage(const Tree& tree);
  int CompareRulePages(const std::filesystem::path& root, std::istream& base, std::ostream& out);
} // namespace architecture_check
