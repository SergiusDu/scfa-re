// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The launch checks and history comparison take their allowances from the same declarations.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code
#pragma once

#include "read-build-text.h"

#include <stdexcept>

namespace architecture_check
{
  inline constexpr auto kLaunchAllowanceFile = "tests/launch/exception-lists.txt";

  struct LaunchAllowance
  {
    std::string file;
    std::vector<std::string> operands;
    int line;
  };

  using LaunchAllowanceLists = std::map<std::string, std::vector<LaunchAllowance>, std::less<>>;

  /** Reads literal declarations. Every row belongs to an explicitly declared list. */
  inline LaunchAllowanceLists ReadLaunchAllowances(
    const std::string& text
  )
  {
    LaunchAllowanceLists lists;
    const auto bad = [](const int line, const char* reason) {
      throw std::runtime_error(std::string(kLaunchAllowanceFile) + ":" + std::to_string(line) + ": " + reason);
    };
    const auto betweenFields = [&](std::string_view gap, const int line, char delimiter = '\0') {
      while (!gap.empty()) {
        const auto first = gap.find_first_not_of(" \t\n\r");
        if (first == std::string_view::npos) {
          break;
        }
        if (gap[first] == delimiter && delimiter != '\0') {
          gap.remove_prefix(first + 1);
          delimiter = '\0';
        } else if (gap[first] == '#') {
          const auto end = gap.find('\n', first);
          gap.remove_prefix(end == std::string_view::npos ? gap.size() : end + 1);
        } else {
          bad(line, "only literal allowance declarations and comments are accepted");
        }
      }
      if (delimiter != '\0') {
        bad(line, "the allowance declaration is incomplete");
      }
    };
    const std::string_view source(text);
    std::size_t end = 0;
    for (const auto& command : ReadCMake(kLaunchAllowanceFile, text)) {
      betweenFields(source.substr(end, command.begin - end), command.line);
      end = command.end;
      const auto& words = command.words;
      if (
        words.empty() || words.front().quoted || words.front().text.empty() ||
        !std::ranges::all_of(words.front().text, IdentifierPart)
      ) {
        bad(command.line, "give the allowance list a literal identifier");
      }
      auto previous = command.begin + command.name.size();
      for (const auto& word : words) {
        const auto start = word.begin - (word.quoted ? 1 : 0);
        betweenFields(source.substr(previous, start - previous), command.line, &word == &words.front() ? '(' : '\0');
        previous = word.end + (word.quoted ? 1 : 0);
      }
      betweenFields(source.substr(previous, end - previous), command.line, ')');
      const auto& name = words.front().text;
      if (command.name == "scfa_allowance_list" && words.size() == 1) {
        if (!lists.try_emplace(name).second) {
          bad(command.line, "declare each allowance list once");
        }
        continue;
      }
      const auto list = lists.find(name);
      if (command.name != "scfa_allowance" || words.size() < 2 || list == lists.end()) {
        bad(command.line, "write scfa_allowance(List \"file\" [\"operand\" ...]) after its list declaration");
      }
      for (const auto& word : std::span(words).subspan(1)) {
        if (!word.quoted || word.text.find_first_of("\\\"\r\n") != std::string::npos) {
          bad(command.line, "the file and each operand must be a simple quoted string");
        }
      }
      if (words[1].text.empty()) {
        bad(command.line, "name the file that the allowance applies to");
      }
      LaunchAllowance row{words[1].text, {}, command.line};
      for (const auto& word : std::span(words).subspan(2)) {
        row.operands.push_back(word.text);
      }
      list->second.push_back(std::move(row));
    }
    betweenFields(source.substr(end), LineAt(text, end));
    return lists;
  }
} // namespace architecture_check
