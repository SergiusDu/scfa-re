// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// The words of one printed object at a time: its lines, its last words and the symbol that a relocation names.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#pragma once

#include "MathCalls.h"

#include <string_view>

namespace scfa::gates::math
{
  /**
   * Calls <take> for each line of <text>, without its end.
   */
  template <class Take>
  void EachLine(std::string_view text, Take&& take)
  {
    while (!text.empty()) {
      const std::size_t end = text.find('\n');
      std::string_view line = text.substr(0, end);
      if (line.ends_with('\r')) { // the tools of a Windows host
        line.remove_suffix(1);
      }
      take(line);
      text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
    }
  }

  std::string_view Trimmed(std::string_view text);
  /**
   * The last word of <text>, which loses it.
   */
  std::string_view TakeLastWord(std::string_view& text);
  bool IsHex(std::string_view text);
  /**
   * Mach-O and Windows' 32-bit objects put a '_' before each name of C.
   */
  bool HasUnderscore(ObjectForm form);
  bool IsCoff(ObjectForm form);
  /**
   * <symbol> as C spells it. In a Windows object __imp_<symbol> is the address of a function in a DLL.
   */
  std::string_view NameInC(std::string_view symbol, ObjectForm form);
  /**
   * The symbol that a relocation in a line of objdump names, of whatever kind it is, "" without one.
   */
  std::string_view Referred(std::string_view line, ObjectForm form);
} // namespace scfa::gates::math
