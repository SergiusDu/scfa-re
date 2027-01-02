#pragma once
// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Finds words in a line of a script or a list for which the rules have no reader, without a regular expression.
// https://github.com/Draiget/scfa-re/blob/master/docs/rules/an-architecture-guard-reads-words.md

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <string_view>
#include <vector>

namespace rules
{
  constexpr bool IsDigit(
    const char letter
  )
  {
    return letter >= '0' && letter <= '9';
  }

  constexpr bool IsLowLetter(
    const char letter
  )
  {
    return letter >= 'a' && letter <= 'z';
  }

  constexpr bool IsHighLetter(
    const char letter
  )
  {
    return letter >= 'A' && letter <= 'Z';
  }

  /**
   * What a name of a language is made of, the same on every system: letters, digits and the low line.
   */
  constexpr bool IsNameLetter(
    const char letter
  )
  {
    return IsLowLetter(letter) || IsHighLetter(letter) || IsDigit(letter) || letter == '_';
  }

  constexpr bool IsBlank(
    const char letter
  )
  {
    return letter == ' ' || (letter >= '\t' && letter <= '\r');
  }

  /**
   * How many letters at the start of `text` are all of the kind that `is` names.
   */
  constexpr std::size_t CountAtStart(
    const std::string_view text,
    const auto& is
  )
  {
    return static_cast<std::size_t>(std::ranges::find_if_not(text, is) - text.begin());
  }

  constexpr std::string_view WithoutBlanksAtStart(
    const std::string_view text
  )
  {
    return text.substr(CountAtStart(text, IsBlank));
  }

  constexpr bool EndsWithOneOf(
    const std::string_view text,
    const std::initializer_list<std::string_view> ends
  )
  {
    return std::ranges::any_of(ends, [text](const std::string_view end) {
      return text.ends_with(end);
    });
  }

  /**
   * Takes `start` from the start of `text`, if it stands there.
   */
  constexpr bool Take(
    std::string_view& text,
    const std::string_view start
  )
  {
    if (!text.starts_with(start)) {
      return false;
    }
    text.remove_prefix(start.size());
    return true;
  }

  /**
   * Takes one of `starts` and gives it, or nothing. One that begins like another stands behind that longer one.
   */
  constexpr std::string_view TakeOneOf(
    std::string_view& text,
    const std::initializer_list<std::string_view> starts
  )
  {
    for (const std::string_view start : starts) {
      if (Take(text, start)) {
        return start;
      }
    }
    return {};
  }

  /**
   * Takes what stands before the next space, and the space. Without one it takes nothing.
   */
  constexpr std::string_view TakeWord(
    std::string_view& text
  )
  {
    const std::size_t space = text.find(' ');
    if (space == std::string_view::npos) {
      return {};
    }
    const std::string_view word = text.substr(0, space);
    text.remove_prefix(space + 1);
    return word;
  }

  /**
   * Where `word` stands alone in `text`, with no letter of a name beside it, and `behind` agrees to what follows; npos
   * if nowhere. The search begins at `from`.
   */
  constexpr std::size_t FindWord(
    const std::string_view text,
    const std::string_view word,
    const auto& behind,
    const std::size_t from = 0
  )
  {
    for (std::size_t at = text.find(word, from); at != std::string_view::npos; at = text.find(word, at + 1)) {
      const std::string_view rest = text.substr(at + word.size());
      if ((at == 0 || !IsNameLetter(text[at - 1])) && (rest.empty() || !IsNameLetter(rest.front())) && behind(rest)) {
        return at;
      }
    }
    return std::string_view::npos;
  }

  constexpr bool HasWord(
    const std::string_view text,
    const std::string_view word,
    const auto& behind
  )
  {
    return FindWord(text, word, behind) != std::string_view::npos;
  }

  constexpr bool HasWord(
    const std::string_view text,
    const std::string_view word
  )
  {
    return HasWord(text, word, [](std::string_view) {
      return true;
    });
  }

  /**
   * Where the first comment of `line` begins: at the start or behind a blank, where `isSign` says yes to the rest. npos
   * without one.
   */
  constexpr std::size_t FindSign(
    const std::string_view line,
    const auto& isSign
  )
  {
    for (std::size_t at = 0; at < line.size(); ++at) {
      if ((at == 0 || IsBlank(line[at - 1])) && isSign(line.substr(at))) {
        return at;
      }
    }
    return std::string_view::npos;
  }

  /**
   * The words of `text` that are made of the letters of a name and of `-`, as an option or a word of `scfa` is.
   */
  constexpr std::vector<std::string_view> WordsWithDashes(
    const std::string_view text
  )
  {
    std::vector<std::string_view> words;
    for (std::size_t at = 0; at < text.size();) {
      const std::size_t size = CountAtStart(text.substr(at), [](const char letter) {
        return IsNameLetter(letter) || letter == '-';
      });
      if (size > 0) {
        words.push_back(text.substr(at, size));
      }
      at += size + 1;
    }
    return words;
  }

  constexpr bool HasOneOfTheWords(
    const std::string_view text,
    const std::initializer_list<std::string_view> words
  )
  {
    return std::ranges::any_of(words, [text](const std::string_view word) {
      return HasWord(text, word);
    });
  }
} // namespace rules
