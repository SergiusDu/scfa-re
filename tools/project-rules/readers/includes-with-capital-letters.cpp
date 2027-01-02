// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Keeps of a source's includes those whose header has a capital letter.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#letters-of-an-include
#include "includes-with-capital-letters.h"

namespace architecture_check
{
  CapitalIncludes KeepCapitalIncludes(
    const std::span<const CppInclude> includes
  )
  {
    CapitalIncludes result;
    for (const auto& include : includes) {
      if (!HasCapital(include.path)) {
        continue;
      }
      result.rows.push_back(
        {static_cast<std::uint32_t>(result.headers.size()),
         static_cast<std::uint32_t>(include.path.size()),
         static_cast<std::uint32_t>(include.line),
         include.quoted}
      );
      result.headers += include.path;
    }
    return result;
  }
} // namespace architecture_check
