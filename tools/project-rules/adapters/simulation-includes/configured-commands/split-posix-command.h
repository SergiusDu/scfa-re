// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Splits a command as a POSIX shell does.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
#pragma once

#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace scfa::simulation_includes
{
  /** Splits a POSIX Ninja compile command without running the shell or expanding its arguments. */
  inline std::vector<std::string> SplitPosixCommand(
    const std::string_view text
  )
  {
    std::vector<std::string> words;
    std::string word;
    char quote = '\0';
    bool present = false;
    for (std::size_t index = 0; index < text.size(); ++index) {
      const char current = text[index];
      if (quote == '\0' && std::string_view(" \t\r\n").contains(current)) {
        if (present) {
          words.push_back(std::move(word));
          word.clear();
          present = false;
        }
        continue;
      }
      present = true;
      if (current == quote && quote != '\0') {
        quote = '\0';
      } else if (quote == '\0' && (current == '"' || current == '\'')) {
        quote = current;
      } else if (current == '\\' && quote != '\'') {
        if (index + 1 == text.size()) {
          throw std::runtime_error("incomplete escape in Ninja compiler command");
        }
        const char next = text[++index];
        if (quote == '"' && next != '"' && next != '\\') {
          word += '\\';
        }
        word += next;
      } else {
        word += current;
      }
    }
    if (quote != '\0') {
      throw std::runtime_error("unterminated quote in Ninja compiler command");
    }
    if (present) {
      words.push_back(std::move(word));
    }
    return words;
  }
} // namespace scfa::simulation_includes
