// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The words and commands of CMake and shell files.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#pragma once

#include "source-tree.h"

#include <algorithm>
#include <cstddef>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace architecture_check
{
  constexpr bool AsciiLetter(
    const char c
  )
  {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
  }

  constexpr bool AsciiDigit(
    const char c
  )
  {
    return c >= '0' && c <= '9';
  }

  constexpr bool IdentifierPart(
    const char c
  )
  {
    return AsciiLetter(c) || AsciiDigit(c) || c == '_';
  }

  /** The texts by their path from the root of the checkout, without the CR that git adds on Windows. */

  struct Word
  {
    std::string text; ///< without the quotes around it
    std::size_t begin = 0;
    std::size_t end = 0;
    bool quoted = false; ///< a text and never the name of a variable, also in `if`
  };

  /** One command of a CMake file, or a whole shell script as the command `sh`. */
  struct Command
  {
    std::string file;
    std::string name;     ///< in lower case, as CMake sees it
    std::string function; ///< the function or macro around it, or ""
    int line = 0;
    std::size_t begin = 0;
    std::size_t end = 0;
    std::vector<Word> words;
    bool expanded = false;

    [[nodiscard]] std::string At(
      const std::size_t index
    ) const
    {
      return index < words.size() ? words[index].text : "";
    }
  };
  using Commands = std::vector<Command>;

  struct CMakeComment
  {
    std::string_view text;
    int line;
    bool standalone;
  };

  enum class PresetPathKind
  {
    Include,
    Toolchain
  };

  struct PresetPath
  {
    PresetPathKind kind;
    std::string path;
    int line;
  };

  inline int LineAt(
    const std::string& text,
    const std::size_t at
  )
  {
    return static_cast<int>(
             std::count(text.begin(), text.begin() + static_cast<long>(std::min(at, text.size())), '\n')
           ) +
      1;
  }

  inline std::string Line(
    const Command& command
  )
  {
    std::string line;
    for (const Word& word : command.words) {
      line += (line.empty() ? "" : " ") + word.text;
    }
    return line;
  }
} // namespace architecture_check
