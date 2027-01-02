// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <string_view>

/** What the static initializers of FileA.cpp, FileB.cpp and FileC.cpp write down, before main() runs. */
namespace initializers_that_ran
{
  struct Record
  {
    char letters[8];
    std::size_t count;
  };

  /** Of a constant, so it is there before the first initializer. */
  extern constinit Record record;

  inline char Add(const char letter) noexcept
  {
    if (record.count < sizeof(record.letters)) {
      record.letters[record.count] = letter;
      ++record.count;
    }
    return letter;
  }

  inline std::string_view Letters() noexcept
  {
    return {record.letters, record.count};
  }
} // namespace initializers_that_ran
