// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Test declarations and links emitted by a source file that guards a document rule.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include <string>
#include <vector>

namespace architecture_check
{
  struct GuardTest
  {
    std::string name;
    int line;
    bool expectsClean;
    bool plantsBreach;
  };

  struct GuardSource
  {
    std::string path;
    std::vector<GuardTest> tests;
    std::vector<std::string> rulePaths;
  };
} // namespace architecture_check
