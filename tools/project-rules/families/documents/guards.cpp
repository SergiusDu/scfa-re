// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks that a documented guard exists, names its rule, and has a planted breach.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "guards.h"

#include <algorithm>

namespace architecture_check
{
  namespace
  {
    bool MayGuard(
      std::string_view path
    )
    {
      constexpr std::array<std::string_view, 6> extensions{".cpp", ".h", ".cmake", ".js", ".py", ".yml"};
      return std::ranges::any_of(extensions, [&](auto suffix) {
        return path.ends_with(suffix);
      });
    }

    bool IsTestName(
      std::string_view text
    )
    {
      const auto dot = text.find('.');
      return dot != std::string_view::npos && dot > 0 && dot + 1 < text.size() && std::ranges::count(text, '.') == 1 &&
        std::ranges::all_of(text, [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '.';
      });
    }
  } // namespace

  void DocumentGuard::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    for (const auto& doc : tree.files) {
      if (!doc.path.starts_with(kRuleDocs)) {
        continue;
      }
      const auto section = std::ranges::find_if(doc.headings, [](const auto& heading) {
        return heading.level == 2 && heading.text == "Guard";
      });
      if (section == doc.headings.end()) {
        continue;
      }
      const auto following = std::find_if(section + 1, doc.headings.end(), [](const auto& heading) {
        return heading.level <= 2;
      });
      const auto say = [&](int line, std::string found, std::string next) {
        faults.push_back(
          {std::string(id),
           doc.path,
           line,
           "guard",
           std::move(found),
           std::move(next) +
             ". See docs/rules/a-rule-is-held-by-code.md and docs/rules/a-rule-is-short-structured-and-linked.md"}
        );
      };
      bool named = false;
      int guards = 0;
      for (const auto& link : doc.links) {
        if (
          link.image || link.line < section->line || (following != doc.headings.end() && link.line >= following->line)
        ) {
          continue;
        }
        const auto path = DocumentLinkPath(doc.path, link.target);
        if (!MayGuard(path)) {
          continue;
        }
        ++guards;
        const auto guard = std::ranges::find(tree.guards, path, &GuardSource::path);
        const bool test = link.codeLabel && path.ends_with(".cpp") && IsTestName(link.text);
        if (guard == tree.guards.end() || (test && !std::ranges::contains(guard->tests, link.text, &GuardTest::name))) {
          say(link.line, "its guard is not there: " + link.text, "Name the guard that took its place");
        } else {
          named |= std::ranges::contains(guard->rulePaths, doc.path);
        }
      }
      if (guards == 0) {
        say(std::max(1, section->line - 1), "it links no guard", "Link the test or check that holds it");
      } else if (!named) {
        say(
          std::max(1, section->line - 1),
          "no message of its guards names it",
          "Write " + doc.path + " into the message of one of them"
        );
      }
    }
  }

  void LegacyTestPlant::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    for (const auto& guard : tree.guards) {
      if (!guard.path.starts_with("tests/launch/")) {
        continue;
      }
      for (const auto& test : guard.tests) {
        const auto name = test.name.substr(test.name.find('.') + 1);
        const auto pair = name + '_';
        if (test.expectsClean && std::ranges::none_of(guard.tests, [&](const auto& other) {
          const auto shortName = std::string_view(other.name).substr(other.name.find('.') + 1);
          return other.plantsBreach && (shortName == name || shortName.starts_with(pair));
        })) {
          faults.push_back(
            {std::string(id),
             guard.path,
             test.line,
             name,
             name + " plants no fault",
             "Add " + name + "_Finds.. with ExpectFound: docs/rules/a-test-is-seen-failing-before-it-counts.md"}
          );
        }
      }
    }
  }
} // namespace architecture_check
