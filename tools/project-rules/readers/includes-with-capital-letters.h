// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Projects the text of a C++ source into its includes with a capital letter.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#letters-of-an-include
#pragma once

#include "../facts/capital-includes.h"
#include "../facts/cpp.h"

#include <span>
#include <string_view>

namespace architecture_check
{
  inline bool HasCapital(
    std::string_view text
  )
  {
    for (const char letter : text) {
      if (letter >= 'A' && letter <= 'Z') {
        return true;
      }
    }
    return false;
  }

  CapitalIncludes KeepCapitalIncludes(std::span<const CppInclude> includes);
} // namespace architecture_check
