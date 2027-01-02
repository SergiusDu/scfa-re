// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// A layer uses itself and those below it, by paths, calls and target names that the text shows.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "../../build/dispatch.h"
#include "../../../readers/read-build-text.h"

#include <cctype>
#include <ranges>

namespace architecture_check
{
  namespace
  {

    bool IsName(
      const std::string& word
    )
    {
      return !word.empty() && std::ranges::all_of(word, [](unsigned char c) {
        return std::isalnum(c) != 0 || c == '_';
      });
    }

    std::string Lower(
      std::string name
    )
    {
      std::ranges::transform(name, name.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
      });
      return name;
    }

    bool HasOuterExpansion(
      const Word& word
    )
    {
      if (!word.quoted && word.text.starts_with('[')) {
        return false; // Bracket arguments are verbatim for the outer command.
      }
      for (std::size_t at = 0; at < word.text.size(); ++at) {
        if (word.text[at] == '\\' && at + 1 < word.text.size()) {
          ++at;
        } else if (word.text[at] == '$') {
          const auto rest = std::string_view(word.text).substr(at);
          if (rest.starts_with("${") || rest.starts_with("$ENV{") || rest.starts_with("$CACHE{")) {
            return true;
          }
        }
      }
      return false;
    }

    /** Decode one layer of quoting before reading the commands passed to EVAL. */
    std::string EvalText(
      const Command& command
    )
    {
      std::string text;
      for (std::size_t i = 2; i < command.words.size(); ++i) {
        const Word& word = command.words[i];
        if (!text.empty()) {
          text += ' ';
        }
        if (!word.quoted && word.text.starts_with('[')) {
          const std::size_t open = word.text.find('[', 1);
          if (open != std::string::npos && word.text.size() >= 2 * (open + 1)) {
            text += word.text.substr(open + 1, word.text.size() - 2 * (open + 1));
            continue;
          }
        }
        for (std::size_t at = 0; at < word.text.size(); ++at) {
          if (word.text[at] == '\\' && at + 1 < word.text.size()) {
            const char escaped = word.text[++at];
            text += escaped == 'n' ? '\n' : escaped == 't' ? '\t' : escaped;
          } else {
            text += word.text[at];
          }
        }
      }
      return text;
    }

    void Expand(
      const Command& command,
      const Command* before,
      const Rows& rows,
      Commands& out,
      Commands& opaque
    )
    {
      if (command.name != "cmake_language") {
        out.push_back(command);
        return;
      }
      const auto file = rows.dispatch.find(command.file);
      const bool eval = command.At(0) == "EVAL";
      const bool namedEval = eval && file != rows.dispatch.end() && !file->second.calls.empty() &&
        command.words.size() == 3 && std::ranges::contains(file->second.eval, command.At(2));
      std::size_t at = 1;
      if (command.At(0) == "DEFER") {
        while (command.At(at) == "DIRECTORY" || command.At(at) == "ID" || command.At(at) == "ID_VAR") {
          at += 2;
        }
        if (command.At(at) != "CALL") {
          if (command.At(at).contains('$')) {
            opaque.push_back(command);
          }
          return; // cancellation and queries do not dispatch
        }
        ++at;
      } else if (eval && command.At(1) == "CODE") {
        if (!namedEval && std::ranges::any_of(command.words | std::views::drop(2), HasOuterExpansion)) {
          opaque.push_back(command);
          return;
        }
        const std::string text = EvalText(command);
        Commands evaluated = ReadCMake(command.file, text);
        // A variable outside a parsed command can supply a command or complete its name.
        std::size_t end = 0;
        bool computed = evaluated.empty();
        for (const Command& each : evaluated) {
          computed |= text.substr(end, each.begin - end).contains('$');
          end = each.end;
        }
        computed |= text.substr(end).contains('$');
        if (!computed) {
          const Command* previous = nullptr;
          for (Command& each : evaluated) {
            each.line += command.line - 1;
            if (each.function.empty()) {
              each.function = command.function;
            }
            each.expanded = true;
            Expand(each, previous, rows, out, opaque);
            previous = &each;
          }
          return;
        }
        at = command.words.size();
      } else if (command.At(0) != "CALL") {
        if (command.At(0).contains('$')) {
          opaque.push_back(command);
        }
        return;
      }
      if (IsName(command.At(at))) {
        Command called = command;
        called.name = Lower(command.At(at));
        called.expanded = true;
        called.words.erase(called.words.begin(), called.words.begin() + static_cast<long>(at + 1));
        Expand(called, before, rows, out, opaque);
        return;
      }
      const bool checked = before != nullptr && before->name == "scfa_allow_dispatch" &&
        before->function == command.function && before->At(1) == command.At(at) &&
        (before->At(0) == "${CMAKE_CURRENT_FUNCTION_LIST_FILE}" || before->At(0) == "${CMAKE_CURRENT_LIST_FILE}");
      if (
        file == rows.dispatch.end() || file->second.calls.empty() ||
        (eval ? !namedEval : !checked || command.At(0) == "DEFER")
      ) {
        opaque.push_back(command);
        return;
      }
      // Check every possible call against the layer, even on a platform where it does not run.
      for (const std::string& candidate : file->second.calls) {
        Command called = command;
        called.name = candidate;
        if (eval) {
          called.words.clear();
          out.push_back(std::move(called));
        } else {
          called.expanded = true;
          called.words.erase(called.words.begin(), called.words.begin() + static_cast<long>(at + 1));
          Expand(called, nullptr, rows, out, opaque);
        }
      }
    }

  } // namespace

  void ReadDispatch(
    const Commands& file,
    const Rows& rows,
    Commands& visible,
    Commands& opaque
  )
  {
    const Command* previous = nullptr;
    for (const Command& command : file) {
      Expand(command, previous, rows, visible, opaque);
      previous = &command;
    }
  }
} // namespace architecture_check
