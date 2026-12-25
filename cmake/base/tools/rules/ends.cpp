// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// How a program ended that the build has started: each call names it and something looks at it, or it stops by itself.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#failing-first-loud-seen
#include "inside.h"

#include <algorithm>
#include <cctype>

namespace rules
{
  namespace
  {
    constexpr const char* kStarts = "execute_process";
    /** A call in a text: what CMake runs later, by cmake_language(EVAL) or from a script that is written. */
    const std::regex kInText(R"(execute_process\(\s*(COMMAND|\$\{))");
    const std::regex kJudged("RESULTS?_VARIABLE|COMMAND_ERROR_IS_FATAL");

    bool TakesEnd(
      const std::string& word
    )
    {
      return word == "RESULT_VARIABLE" || word == "RESULTS_VARIABLE";
    }

    /** Whether `command` does something with the variable `name`, more than to set it. */
    bool LooksAt(
      const Command& command,
      const std::string& name
    )
    {
      const auto isPart = [](const char c) {
        return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_';
      };
      for (std::size_t at = 0; at < command.words.size(); ++at) {
        const bool sets = at == 0 ? command.name == "set" || command.name == "unset"
                                  : command.name == kStarts && TakesEnd(command.words[at - 1].text);
        if (sets) {
          continue;
        }
        const std::string& word = command.words[at].text;
        for (std::size_t from = word.find(name); from != std::string::npos; from = word.find(name, from + 1)) {
          const std::size_t behind = from + name.size();
          if ((from == 0 || !isPart(word[from - 1])) && (behind == word.size() || !isPart(word[behind]))) {
            return true;
          }
        }
      }
      return false;
    }
  } // namespace

  void Ends(
    const Tree& tree,
    Faults& faults
  )
  {
    ForEachCMake(tree, [&](const std::string& name, const Commands& commands) {
      const auto wrong = [&](const int line, const std::string& found) {
        faults.push_back(
          {"program-unjudged",
           name,
           line,
           kStarts,
           found,
           "Call scfa_run, or scfa_ask with the ENDS that are an answer; where no end is a fault, with EACH_END_BECAUSE"}
        );
      };
      for (const Command& command : commands) {
        // ---- A call in a text that is run later ----
        for (const Word& word : command.words) {
          if (!word.text.contains(kStarts)) { // most of them, and a pattern costs a thousand times as much
            continue;
          }
          std::sregex_iterator call(word.text.begin(), word.text.end(), kInText);
          for (; call != std::sregex_iterator(); ++call) {
            const auto next = std::next(call);
            const auto begin = static_cast<std::size_t>(call->position());
            const auto end = next == std::sregex_iterator() ? word.text.size() : static_cast<std::size_t>(next->position());
            if (!std::regex_search(word.text.substr(begin, end - begin), kJudged)) {
              wrong(command.line, "a text with execute_process(...) that names no end of its program");
            }
          }
        }
        // ---- A call ----
        if (command.name != kStarts || std::ranges::any_of(command.words, [](const Word& word) {
              return word.text == "COMMAND_ERROR_IS_FATAL";
            })) {
          continue;
        }
        const auto takes = std::ranges::find_if(command.words, [](const Word& word) {
          return TakesEnd(word.text);
        });
        const std::string shown = "execute_process(" + command.At(0) + " " + command.At(1) + " ...)";
        if (takes == command.words.end() || std::next(takes) == command.words.end()) {
          wrong(command.line, shown + " names no end of its program");
          continue;
        }
        const std::string end = std::next(takes)->text;
        // A computed name is the caller's variable. One at file level is seen by each function that is called there.
        if (!end.contains("${") && std::ranges::none_of(commands, [&](const Command& other) {
              return (command.function.empty() || other.function == command.function) && LooksAt(other, end);
            })) {
          wrong(command.line, shown + " takes the end into `" + end + "`, and nothing looks at it");
        }
      }
    });
  }
} // namespace rules
