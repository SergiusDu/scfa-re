// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// How the files of the build are read as text: see read.h beside it.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "read.h"

#include <cctype>

namespace rules
{
  int LineAt(
    const std::string& text,
    const std::size_t at
  )
  {
    return static_cast<int>(
             std::count(text.begin(), text.begin() + static_cast<long>(std::min(at, text.size())), '\n')
           ) +
      1;
  }

  Commands ReadCMake(
    const std::string& file,
    const std::string& text
  )
  {
    Commands commands;
    std::string function;
    std::size_t at = 0;
    const std::size_t size = text.size();
    const auto bracket = [&](const std::size_t open) -> std::size_t { // the end of [==[ ... ]==], or 0
      std::size_t equals = open + 1;
      while (equals < size && text[equals] == '=') {
        ++equals;
      }
      if (equals >= size || text[equals] != '[') {
        return 0;
      }
      const std::string close = "]" + std::string(equals - open - 1, '=') + "]";
      const std::size_t end = text.find(close, equals);
      return end == std::string::npos ? size : end + close.size();
    };
    const auto skip = [&] { // spaces and comments
      while (at < size) {
        if (std::isspace(static_cast<unsigned char>(text[at])) != 0) {
          ++at;
        } else if (text[at] == '#') {
          const std::size_t end = at + 1 < size && text[at + 1] == '[' ? bracket(at + 1) : 0;
          at = end != 0 ? end : std::min(text.find('\n', at), size);
        } else {
          return;
        }
      }
    };
    for (skip(); at < size; skip()) {
      const std::size_t begin = at;
      while (at < size && (std::isalnum(static_cast<unsigned char>(text[at])) != 0 || text[at] == '_')) {
        ++at;
      }
      if (at == begin) {
        ++at; // no CMake; go on behind it
        continue;
      }
      Command command{file, text.substr(begin, at - begin), "", 0, begin, begin, {}};
      std::ranges::transform(command.name, command.name.begin(), [](const unsigned char c) {
        return static_cast<char>(std::tolower(c));
      });
      skip();
      if (at >= size || text[at] != '(') {
        continue;
      }
      ++at;
      int depth = 1;
      for (skip(); at < size; skip()) {
        const std::size_t start = at;
        if (text[at] == '(' || text[at] == ')') {
          depth += text[at] == '(' ? 1 : -1;
          ++at;
          if (depth == 0) {
            break;
          }
          continue;
        }
        if (const std::size_t end = text[at] == '[' ? bracket(at) : 0; end != 0) {
          at = end;
          command.words.push_back({text.substr(start, at - start), start, at});
          continue;
        }
        if (text[at] == '"') {
          for (++at; at < size && text[at] != '"'; ++at) {
            at += text[at] == '\\' ? 1 : 0;
          }
          command.words.push_back({text.substr(start + 1, at - start - 1), start + 1, at, true});
          ++at;
          continue;
        }
        while (at < size && std::isspace(static_cast<unsigned char>(text[at])) == 0 && text[at] != '(' &&
               text[at] != ')' && text[at] != '#') {
          if (text[at] == '"') { // name="a b"
            at = std::min(text.find('"', at + 1), size - 1);
          }
          at += text[at] == '\\' ? 2 : 1;
        }
        at = std::min(at, size);
        command.words.push_back({text.substr(start, at - start), start, at});
      }
      command.line = LineAt(text, begin);
      command.end = at;
      if (command.name == "function" || command.name == "macro") {
        function = command.At(0);
      } else if (command.name == "endfunction" || command.name == "endmacro") {
        function.clear();
      }
      command.function = function;
      commands.push_back(std::move(command));
    }
    return commands;
  }

  Commands ReadShell(
    const std::string& file,
    const std::string& text
  )
  {
    Command all{file, "sh", "", 1, 0, text.size(), {}};
    for (std::size_t at = 0; at < text.size();) {
      if (std::isspace(static_cast<unsigned char>(text[at])) != 0) {
        ++at;
        continue;
      }
      if (text[at] == '#') {
        at = std::min(text.find('\n', at), text.size());
        continue;
      }
      const std::size_t begin = at;
      at = std::min(text.find_first_of(" \t\n", at), text.size());
      std::string word = text.substr(begin, at - begin);
      std::erase_if(word, [](const char c) {
        return c == '"' || c == '\'';
      });
      all.words.push_back({word, begin, at});
    }
    return {all};
  }

  std::string Line(
    const Command& command
  )
  {
    std::string line;
    for (const Word& word : command.words) {
      line += (line.empty() ? "" : " ") + word.text;
    }
    return line;
  }
} // namespace rules
