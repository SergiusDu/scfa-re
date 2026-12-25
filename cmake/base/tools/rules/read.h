// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads the files of the build as text: the commands of a CMake file and the words of a shell script. It needs nothing
// but the standard library, as the program of the rules is there before anything else is.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#pragma once

#include <algorithm>
#include <cstddef>
#include <map>
#include <regex>
#include <string>
#include <vector>

namespace rules
{
  /** The texts by their path from the root of the checkout, without the CR that git adds on Windows. */
  using Texts = std::map<std::string, std::string>;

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

    [[nodiscard]] bool Has(
      const std::regex& pattern
    ) const
    {
      return std::ranges::any_of(words, [&](const Word& word) {
        return std::regex_search(word.text, pattern);
      });
    }
    [[nodiscard]] std::string At(
      const std::size_t index
    ) const
    {
      return index < words.size() ? words[index].text : "";
    }
  };
  using Commands = std::vector<Command>;

  /** The number of the line at `at`. */
  int LineAt(const std::string& text, std::size_t at);

  /** The commands of a CMake file. Comments, spaces, line breaks and quotes make no difference. */
  Commands ReadCMake(const std::string& file, const std::string& text);

  /** A shell script as one command with all its words, without comments and quotes. */
  Commands ReadShell(const std::string& file, const std::string& text);

  /** The words of a command with one space between them. */
  std::string Line(const Command& command);
} // namespace rules
