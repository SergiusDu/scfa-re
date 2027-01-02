// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The includes of one C++ source whose header is written with a capital letter.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#letters-of-an-include
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace architecture_check
{
  struct CapitalInclude
  {
    std::uint32_t begin = 0; ///< of its header in CapitalIncludes::headers
    std::uint32_t size = 0;
    std::uint32_t line = 0;
    bool quoted = false;
  };

  /** Some thousand files have about ten each, so a file keeps its headers in one text and not in a text for each. */
  struct CapitalIncludes
  {
    std::string headers;
    std::vector<CapitalInclude> rows;

    std::string_view HeaderOf(
      const CapitalInclude& row
    ) const
    {
      return std::string_view(headers).substr(row.begin, row.size);
    }
  };
} // namespace architecture_check
