// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#pragma once

#include <istream>
#include <string>

namespace benchmark_report
{
  /// The next line of what another program wrote, without its end. On Windows CMake and others end a line with two letters,
  /// and a file read byte by byte keeps the first of them.
  inline std::istream& ReadToolTextLine(
    std::istream& text,
    std::string& line
  )
  {
    if (std::getline(text, line) && line.ends_with('\r')) {
      line.pop_back();
    }
    return text;
  }
} // namespace benchmark_report
