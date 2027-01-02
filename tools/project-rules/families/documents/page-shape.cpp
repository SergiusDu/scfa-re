// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks the parts, the size and the words of each rule page. Where its links lead: link-targets.cpp.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#document-rules
#include "page-shape.h"

#include "../../facts/version-words.h"

#include <algorithm>

namespace architecture_check
{
  namespace
  {
    constexpr std::size_t maximumBytes = 2400;
    constexpr std::array<std::string_view, 5> parts{"Why", "How", "Example", "Guard", "Exception"};

    bool PathCharacter(
      char c
    )
    {
      return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '.' ||
        c == '/' || c == '-';
    }

    bool NamesFile(
      std::string_view text
    )
    {
      constexpr std::array<std::string_view, 12> endings{
        ".cmake", ".cpp", ".h", ".md", ".json", ".js", ".py", ".sh", ".txt", ".toml", ".yml", ".yaml"
      };
      return text.contains('/') || std::ranges::any_of(endings, [&](auto ending) {
        return text.ends_with(ending);
      });
    }

    std::string FirstVersion(
      std::string_view line
    )
    {
      for (const auto& version : VersionsIn(line)) {
        if (version.value.contains('.')) {
          return version.value;
        }
      }
      constexpr std::array<std::string_view, 9> tools{
        "clang", "clang-cl", "CMake", "Ninja", "NDK", "Xcode", "Python", "SDK", "LLVM"
      };
      for (auto name : tools) {
        const auto at = line.find(std::string(name) + ' ');
        if (at == std::string_view::npos || (at && PathCharacter(line[at - 1]))) {
          continue;
        }
        const auto value = line.substr(at + name.size() + 1);
        const auto digits = std::min(value.find_first_not_of("0123456789"), value.size());
        if (digits) {
          return std::string(line.substr(at, name.size() + 1 + digits));
        }
      }
      return {};
    }
  } // namespace

  void RuleDocumentShape::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    for (const auto& doc : tree.files) {
      if (!doc.path.starts_with(kRuleDocs)) {
        continue;
      }
      const auto say = [&](int line, std::string found, std::string next) {
        faults.push_back(
          {std::string(id),
           doc.path,
           line,
           "shape",
           std::move(found),
           std::move(next) + ". See docs/rules/a-rule-is-short-structured-and-linked.md"}
        );
      };
      if (doc.bytes > maximumBytes) {
        say(
          1,
          "it has " + std::to_string(doc.bytes) + " bytes, more than " + std::to_string(maximumBytes),
          "Compress it, or make two rules of it"
        );
      }
      if (
        !doc.introductoryQuote || doc.headings.empty() || doc.headings.front().line != 1 ||
        doc.headings.front().level != 1
      ) {
        say(3, "the rule itself is no quote below the title", "Write it as a block quote");
      }
      std::vector<std::string_view> headings;
      for (const auto& heading : doc.headings) {
        if (heading.level == 2) {
          headings.push_back(heading.text);
        }
      }
      if (!std::ranges::equal(headings, parts)) {
        say(1, "its parts are not Why, How, Example, Guard, Exception", "Write each, in this order");
      }
      for (const auto& line : doc.unlinked) {
        if (std::ranges::any_of(doc.headings, [&](const auto& heading) {
          return heading.level == 1 && heading.line == line.line;
        })) {
          continue;
        }
        const std::string_view text = line.text;
        for (std::size_t at = 0; at < text.size();) {
          if (!PathCharacter(text[at])) {
            ++at;
            continue;
          }
          const auto start = at;
          do {
            ++at;
          } while (at < text.size() && PathCharacter(text[at]));
          auto word = text.substr(start, at - start);
          while (word.ends_with('.')) {
            word.remove_suffix(1);
          }
          if (NamesFile(word) && DocumentPathExists(tree, word)) {
            say(line.line, "a path without a link: " + std::string(word), "Link it");
          }
        }
        if (const auto version = FirstVersion(text); !version.empty()) {
          say(line.line, "a version: " + version, "Link the file that has it");
        }
      }
    }
  }
} // namespace architecture_check
