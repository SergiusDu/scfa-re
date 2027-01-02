// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Compares every list of exceptions with what it was before a change.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code
#pragma once

#include <filesystem>
#include <iosfwd>
#include <string>

namespace architecture_check
{
  /**
   * @param files what `git ls-files -z -t --cached --others --exclude-standard` prints: `? ` stands before a file that
   * git was not told about.
   * @param diff what `git diff -M --unified=0` prints between the state before the change and the files as they are.
   * @return 0 when no exception is for new code, else 1; `out` has the refusals.
   */
  int RefuseExceptionsForNewCode(
    const std::filesystem::path& root,
    const std::string& files,
    const std::string& diff,
    const std::string& today,
    std::ostream& out
  );
} // namespace architecture_check
