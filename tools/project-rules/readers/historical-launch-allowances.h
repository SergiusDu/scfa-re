// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads allowance lists from Git snapshots made before they moved to declarations.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code
#pragma once

#include "launch-allowances.h"

namespace architecture_check
{
  /** All words that the alternatives of `pattern` match, from `at` up to a `)` or the end. */
  inline std::vector<std::string> WordsOfPattern(
    const std::string_view pattern,
    std::size_t& at
  )
  {
    std::vector<std::string> all;
    std::vector<std::string> words{""};
    for (; at < pattern.size() && pattern[at] != ')'; ++at) {
      std::vector<std::string> next;
      if (pattern[at] == '|') {
        all.insert(all.end(), words.begin(), words.end());
        words = {""};
        continue;
      }
      if (pattern[at] == '(') {
        next = WordsOfPattern(pattern, ++at);
        if (at == pattern.size()) {
          throw std::runtime_error("a group of the pattern has no end");
        }
      } else {
        const bool escaped = pattern[at] == '\\';
        at += escaped ? 1 : 0;
        if (
          at == pattern.size() ||
          (escaped ? IdentifierPart(pattern[at]) : std::string_view(".*+?[]{}^$").contains(pattern[at]))
        ) {
          throw std::runtime_error("the pattern matches more than words that it names");
        }
        next = {std::string(1, pattern[at])};
      }
      std::vector<std::string> longer;
      for (const auto& word : words) {
        for (const auto& end : next) {
          longer.push_back(word + end);
        }
      }
      words = std::move(longer);
    }
    all.insert(all.end(), words.begin(), words.end());
    return all;
  }

  /**
   * The rows of a list that was one regular expression of "<file> <function> <variable>". Each word that it matched is
   * written out; one that matches words which it does not name is no list, and is refused.
   */
  inline std::vector<LaunchAllowance> RowsOfPattern(
    const std::string_view pattern,
    const int line
  )
  {
    std::size_t at = 0;
    const auto words = WordsOfPattern(pattern, at);
    if (at != pattern.size()) {
      throw std::runtime_error("a group of the pattern has no beginning");
    }
    std::vector<LaunchAllowance> rows;
    for (const auto& word : words) {
      const auto file = word.find(' ');
      const auto function = word.find(' ', file + 1);
      if (file == 0 || file == word.npos || function == word.npos || word.find(' ', function + 1) != word.npos) {
        throw std::runtime_error("the pattern allows what is no file, function and variable: " + word);
      }
      const LaunchAllowance row{word.substr(0, file), {word.substr(file + 1, function - file - 1)}, line};
      auto same = std::ranges::find_if(rows, [&](const auto& other) {
        return other.file == row.file && other.operands.front() == row.operands.front();
      });
      if (same == rows.end()) {
        same = rows.insert(rows.end(), row);
      }
      same->operands.push_back(word.substr(function + 1));
    }
    return rows;
  }

  /** Imports historical snapshots from before the launch checks used the declaration file. */
  inline std::vector<LaunchAllowance> ReadLegacyLaunchList(
    const std::string& file,
    const std::string& text,
    const std::string_view name,
    const bool keepsOperands
  )
  {
    const auto cpp = ReadCpp(file, text, CppDetail::Tokens);
    const auto tokens = std::span(cpp.tokens);
    for (std::size_t at = 0; at + 1 < tokens.size(); ++at) {
      if (tokens[at].text != name) {
        continue;
      }
      std::size_t open = at + 1;
      if (open + 2 < tokens.size() && tokens[open].text == "[" && tokens[open + 1].text == "]") {
        open += 2;
      }
      if (tokens[open].text != "{") {
        continue;
      }
      std::string pattern;
      std::size_t behind = open + 1;
      for (; behind < tokens.size() && tokens[behind].text.starts_with("R\"("); ++behind) {
        pattern += tokens[behind].text.substr(3, tokens[behind].text.size() - 5);
      }
      if (!pattern.empty()) {
        if (behind == tokens.size() || tokens[behind].text != "}" || !keepsOperands) {
          break;
        }
        return RowsOfPattern(pattern, tokens[at].line);
      }
      std::vector<LaunchAllowance> rows;
      unsigned depth = 1;
      for (const auto& token : tokens.subspan(open + 1)) {
        if (token.text == "{") {
          if (++depth == 2) {
            rows.push_back({{}, {}, token.line});
          }
        } else if (token.text == "}") {
          if (depth == 2 && rows.back().file.empty()) {
            break;
          }
          if (--depth == 0) {
            return rows;
          }
        } else if (depth >= 2 && token.text.starts_with('"') && token.text.ends_with('"')) {
          const auto literal = token.text.substr(1, token.text.size() - 2);
          if (rows.back().file.empty()) {
            rows.back().file = literal;
          } else if (keepsOperands) {
            rows.back().operands.emplace_back(literal);
          }
        } else if (token.text != ",") {
          break;
        }
      }
    }
    throw std::runtime_error(file + ": cannot read the historical allowance declaration " + std::string(name));
  }

  inline LaunchAllowanceLists HistoricalLaunchAllowances(
    const Texts& texts
  )
  {
    if (const auto declared = texts.find(kLaunchAllowanceFile); declared != texts.end()) {
      return ReadLaunchAllowances(declared->second);
    }
    constexpr auto entry = "tests/launch/EntryRules.cpp";
    constexpr auto script = "tests/launch/ScriptRules.cpp";
    return {
      {"kBuildThemselves", ReadLegacyLaunchList(entry, texts.at(entry), "kBuildThemselves", false)},
      {"kStillThere", ReadLegacyLaunchList(script, texts.at(script), "kStillThere", true)},
      {"kShortLists", ReadLegacyLaunchList(script, texts.at(script), "kShortLists", true)}
    };
  }
} // namespace architecture_check
