// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Reads one CMake function and one list of a Markdown page.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#conditions-of-workflows

#include "read-workflow-starts.h"

#include "../../../readers/read-expression.h"

namespace architecture_check
{
  std::optional<WorkflowCondition> ReadCheckCondition(
    std::span<const Command> commands
  )
  {
    std::optional<WorkflowCondition> condition;
    for (const auto& command : commands) {
      if (command.function != "scfa_check_condition" || command.name != "set" || command.At(0) != "${out}") {
        continue;
      }
      if (condition || command.words.size() != 3 || command.At(2) != "PARENT_SCOPE") {
        return std::nullopt;
      }
      const auto words = command.At(1);
      auto expression = ReadCondition(words);
      if (!expression) {
        return std::nullopt;
      }
      condition = WorkflowCondition{{words, command.line, command.line}, std::move(*expression)};
    }
    return condition;
  }

  namespace
  {
    /** What is left of a line without its comments. `open` goes on to the next line. */
    std::string WithoutComments(
      std::string_view line,
      bool& open
    )
    {
      std::string left;
      while (true) {
        if (open) {
          const auto end = line.find("-->");
          if (end == line.npos) {
            return left;
          }
          line.remove_prefix(end + 3);
          open = false;
        }
        const auto begin = line.find("<!--");
        left += line.substr(0, begin);
        if (begin == line.npos) {
          return left;
        }
        line.remove_prefix(begin + 4);
        open = true;
      }
    }

    std::string WorkflowOfRow(
      std::string_view row
    )
    {
      constexpr std::string_view bold = "**";
      if (!row.starts_with(bold)) {
        return {};
      }
      row.remove_prefix(bold.size());
      const auto end = row.find(bold);
      const auto reason = end == row.npos ? std::string_view{} : row.substr(end + bold.size());
      constexpr std::string_view separator = ": ";
      return reason.starts_with(separator) && reason.size() > separator.size() ? std::string(row.substr(0, end))
                                                                               : std::string{};
    }
  } // namespace

  ForkGuide ReadForkGuide(
    std::string_view page
  )
  {
    constexpr std::string_view heading = "### Workflows you cannot run by hand in a fork";
    constexpr std::string_view spaces = " \t\r";
    ForkGuide guide;
    std::string fence;
    bool inComment = false;
    bool inList = false;
    for (int number = 1; !page.empty(); ++number) {
      const auto end = std::min(page.find('\n'), page.size());
      std::string line =
        fence.empty() ? WithoutComments(page.substr(0, end), inComment) : std::string(page.substr(0, end));
      page.remove_prefix(std::min(end + 1, page.size()));
      line.erase(line.find_last_not_of(spaces) + 1);
      const auto text = std::string_view(line).substr(std::min(line.find_first_not_of(' '), line.size()));
      if (!fence.empty()) {
        // A block ends at its own mark, as long as the first one or longer, alone on its line.
        if (text.starts_with(fence) && text.find_first_not_of(fence.front()) == text.npos) {
          fence.clear();
        }
      } else if (text.starts_with("```") || text.starts_with("~~~")) {
        fence = text.substr(0, std::min(text.find_first_not_of(text.front()), text.size()));
      } else if (line == heading) {
        inList = true;
        guide.line = number;
      } else if (line.starts_with('#')) {
        inList = false;
      } else if (inList && (line.starts_with("- ") || line.starts_with("* ") || line.starts_with("+ "))) {
        guide.rows.push_back({WorkflowOfRow(std::string_view(line).substr(2)), number, number});
      }
    }
    return guide;
  }
} // namespace architecture_check
