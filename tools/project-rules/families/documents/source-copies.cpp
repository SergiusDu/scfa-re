// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Counts in each block of a page how many names of one source it says itself.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#document-rules
#include "source-copies.h"

#include <algorithm>
#include <map>

namespace architecture_check
{
  namespace
  {
    constexpr std::size_t many = 3; // one or two are named because the text speaks of just these

    using NamesOfSources = std::map<std::string, std::string_view, std::less<>>;

    /** The program that a command adds, or "". A test's is named by PROGRAM, else by the test. */
    std::string TestProgram(
      const Command& command
    )
    {
      if (command.name == "scfa_test") {
        const auto named = std::ranges::find(command.words, "PROGRAM", &Word::text);
        return named != command.words.end() && named + 1 != command.words.end() ? (named + 1)->text
                                                                                : "scfa_" + command.At(0) + "_tests";
      }
      return command.name == "add_executable" || command.name == "scfa_target" ? command.At(0) : std::string();
    }

    /** The names that change with the project, each with its source. */
    NamesOfSources ReadNames(
      const DocumentTree& tree
    )
    {
      NamesOfSources names;
      for (const auto& preset : tree.presets) {
        names.try_emplace(preset, "the presets, CMakePresets.json");
      }
      for (const auto& [file, commands] : tree.commands) {
        for (const auto& command : commands) {
          if (
            file == "cmake/settings/modes.cmake" && command.name == "scfa_switch" &&
            command.At(1).starts_with("SCFA_")
          ) {
            names.try_emplace(command.At(1), "the switches of a build, cmake/settings/modes.cmake");
          }
          const auto program = TestProgram(command);
          if (program.starts_with("scfa_") && program.ends_with("_tests")) {
            names.try_emplace(program, "the test programs, which the files of CMake add");
          }
        }
      }
      return names;
    }

    /** Whether the page tells what was on a day. */
    bool TellsOfADay(
      std::string_view path
    )
    {
      return path.starts_with("docs/changelog/") || path.starts_with("docs/measurements/");
    }

    bool NameCharacter(
      char c
    )
    {
      return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
    }

    /** Whether both lines are rows of one table. */
    bool InTable(
      const MarkdownFile& page,
      int first,
      int second
    )
    {
      return std::ranges::any_of(page.tables, [&](const MarkdownTable& table) {
        const auto has = [&](int line) {
          return std::ranges::any_of(table.rows, [&](const auto& row) {
            return !row.empty() && row.front().line == line;
          });
        };
        return has(first) && has(second);
      });
    }

    /** What each line says itself: without links, and without code that has a blank, which one types. */
    std::map<int, std::string> OwnWords(
      const MarkdownFile& page
    )
    {
      std::map<int, std::string> lines;
      for (const auto& text : page.prose) {
        lines.try_emplace(text.line); // a line of links alone still belongs to its block
      }
      for (const auto& text : page.unlinked) {
        lines[text.line] += text.text + ' ';
      }
      for (const auto& code : page.code) {
        if (code.block || !code.text.contains(' ')) {
          continue;
        }
        auto& line = lines[code.line];
        if (const auto at = line.find(code.text); at != line.npos) {
          line.erase(at, code.text.size());
        }
      }
      return lines;
    }
  } // namespace

  void DocumentSourceCopy::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    const auto names = ReadNames(tree);
    for (const auto& page : tree.files) {
      if (TellsOfADay(page.path)) {
        continue;
      }
      std::map<std::string_view, std::set<std::string_view>> found; // in the block so far, by its source
      int begin = 1; // a page whose first line has text opens its first block there
      int last = 0;
      const auto close = [&] {
        for (const auto& [source, said] : found) {
          if (said.size() < many) {
            continue;
          }
          std::string list;
          for (const auto name : said) {
            list += (list.empty() ? "" : ", ") + std::string(name);
          }
          faults.push_back(
            {std::string(id),
             page.path,
             begin,
             "copy",
             "a copy of " + std::string(source) + ": " + list,
             "Link the source and leave the list out. See docs/rules/a-document-links-what-changes.md"}
          );
        }
        found.clear();
      };
      const auto lines = OwnWords(page);
      for (const auto& [number, line] : lines) {
        // Below a table's first row stands the line that only rules it off, which has no text.
        if (number > last + 1 && !(number == last + 2 && InTable(page, last, number))) {
          close();
          begin = number;
        }
        last = number;
        for (auto at = line.begin(); at != line.end();) {
          const auto from = std::find_if(at, line.end(), NameCharacter);
          at = std::find_if_not(from, line.end(), NameCharacter);
          if (const auto name = names.find(std::string_view(from, at)); name != names.end()) {
            found[name->second].insert(name->first);
          }
        }
      }
      close();
    }
  }
} // namespace architecture_check
