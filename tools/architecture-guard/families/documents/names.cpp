// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks rule titles and registration in the contributing guide.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#document-rules
#include "names.h"

#include <algorithm>
#include <array>
#include <ranges>

namespace architecture_check
{
  namespace
  {
    std::string Hyphened(
      std::string_view text
    )
    {
      std::string name;
      for (const char c : text) {
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
          name += c;
        } else if (c >= 'A' && c <= 'Z') {
          name += static_cast<char>(c - 'A' + 'a');
        } else if (!name.empty() && name.back() != '-') {
          name += '-';
        }
      }
      if (!name.empty() && name.back() == '-') {
        name.pop_back();
      }
      return name;
    }

    constexpr std::array<std::string_view, 31> verbs{
      "is",    "are",   "has",     "have",   "may",     "must",   "stands", "stand",  "stops", "take", "takes",
      "needs", "need",  "passes",  "serves", "says",    "counts", "comes",  "stays",  "goes",  "runs", "names",
      "ends",  "waits", "changes", "does",   "deletes", "prints", "fails",  "brings", "reads"
    };

    bool Vague(
      std::string_view name
    )
    {
      constexpr std::array<std::string_view, 13> generic{
        "misc",
        "general",
        "guideline",
        "guidelines",
        "policy",
        "policies",
        "rule-for",
        "rules-for",
        "rule-about",
        "rules-about",
        "rule-of",
        "rules-of",
        "etc"
      };
      const std::string bounded = "-" + std::string(name) + "-";
      return std::ranges::any_of(generic, [&](std::string_view word) {
        return bounded.contains("-" + std::string(word) + "-");
      });
    }
  } // namespace

  void DocumentRuleName::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    std::set<std::string> linked;
    for (const auto& doc : tree.files) {
      if (doc.path == kContributingDoc) {
        for (const auto& link : doc.links) {
          if (!link.image) {
            linked.insert(DocumentLinkPath(doc.path, link.target));
          }
        }
      }
    }
    for (const auto& doc : tree.files) {
      if (!doc.path.starts_with(kRuleDocs)) {
        continue;
      }
      const auto name = std::string_view(doc.path).substr(
        kRuleDocs.size(), doc.path.size() - kRuleDocs.size() - std::string_view(".md").size()
      );
      const auto say = [&](std::string found, std::string next) {
        faults.push_back(
          {std::string(id),
           doc.path,
           1,
           "name",
           std::move(found),
           std::move(next) + ". See docs/rules/a-rule-file-is-named-by-its-rule.md"}
        );
      };
      auto parts = name | std::views::split('-');
      if (std::ranges::any_of(parts, [](const auto& word) {
        return word.empty() || std::ranges::any_of(word, [](char c) {
          return c < 'a' || c > 'z';
        });
      })) {
        say(std::string(name) + " has more than small letters and hyphens", "Write it as a sentence, without numbers");
      }
      if (std::ranges::count(name, '-') < 3) {
        say(std::string(name) + " has fewer than four words", "Write the whole rule");
      }
      if (Vague(name)) {
        say(std::string(name) + " names a drawer, not a rule", "Say what has to be so");
      }
      if (std::ranges::none_of(parts, [](const auto& word) {
        return !word.empty() && std::ranges::contains(verbs, std::string_view(word.begin(), word.end()));
      })) {
        say(std::string(name) + " has no verb", "Say who does what");
      }
      const auto title = std::ranges::find(doc.headings, 1, &MarkdownHeading::level);
      if (
        title == doc.headings.end() || title->line != 1 || Hyphened(title->text) != name ||
        std::ranges::count(doc.headings, 1, &MarkdownHeading::level) != 1
      ) {
        say("its title is not its name", "Begin the file with `# ` and the words of its name");
      }
      if (!linked.contains(doc.path)) {
        say(std::string(kContributingDoc) + " has no link to it", "Add its line to the section Rules");
      }
    }
  }
} // namespace architecture_check
