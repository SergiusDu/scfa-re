// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// What `git diff -M --unified=0` says, and by it the text of a file before the change.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code
#pragma once

#include "../facts/exception-history.h"

#include <string_view>

namespace architecture_check
{
  /** One place that a change touched: the lines that are there now, and the text that stood there before. */
  struct DiffPlace
  {
    LineRange now; ///< `last` is less than `first` where lines were only taken out behind `last`
    std::string before;
  };

  struct FileDiff
  {
    std::string from; ///< empty for a new file
    std::string to;   ///< empty for a file that is gone
    std::vector<DiffPlace> places;
  };

  /** Throws when a line is not of the form that git writes: what is not understood must not look unchanged. */
  std::vector<FileDiff> ReadUnifiedDiff(std::string_view text);

  /** `now` with each place of `diff` put back. */
  std::string TextBefore(std::string_view now, const FileDiff& diff);
} // namespace architecture_check
