// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Recognizes issue references and words that mark unfinished work in comments.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "commands.h"

#include <array>
#include <cctype>

namespace architecture_check
{
  inline bool NamesUnfinishedWork(
    const std::string_view text
  )
  {
    std::string small(text);
    std::ranges::transform(small, small.begin(), [](const unsigned char c) {
      return static_cast<char>(std::tolower(c));
    });
    static constexpr std::array cues{
      "around", "for now", "tempor", "todo", "fixme", "xxx", "hack", "quick", "kludge", "gap"
    };
    if (std::ranges::none_of(cues, [&](const std::string_view cue) {
      return small.contains(cue);
    })) {
      return false;
    }
    const auto endsWord = [](const std::string_view value, const std::size_t at) {
      return at == value.size() || !IdentifierPart(value[at]);
    };
    for (std::size_t at = 0; at < text.size(); ++at) {
      if (at == 0 || !IdentifierPart(text[at - 1])) {
        for (const std::string_view mark : {"TODO", "FIXME", "XXX", "HACK"}) {
          if (text.substr(at).starts_with(mark) && endsWord(text, at + mark.size())) {
            return true;
          }
        }
      }
      if (
        at != 0 && std::isspace(static_cast<unsigned char>(text[at - 1])) == 0 &&
        !std::string_view("(\"'").contains(text[at - 1])
      ) {
        continue;
      }
      auto rest = std::string_view(small).substr(at);
      for (const std::string_view phrase :
           {"for now",
            "temporarily",
            "quick fix",
            "quick patch",
            "kludge",
            "hack",
            "hacks",
            "stopgap",
            "stop-gap",
            "temporary fix",
            "temporary cure",
            "temporary solution",
            "temporary measure",
            "temporary hack",
            "temporary patch"}) {
        if (rest.starts_with(phrase) && endsWord(rest, phrase.size())) {
          return true;
        }
      }
      if (rest.starts_with("temporary") && (rest.size() == 9 || std::string_view(":.,;").contains(rest[9]))) {
        return true;
      }
      for (const std::string_view work : {"work", "works", "worked", "working"}) {
        if (!rest.starts_with(work)) {
          continue;
        }
        auto around = rest.substr(work.size());
        if (around.starts_with(' ') || around.starts_with('-')) {
          around.remove_prefix(1);
        }
        if (
          around.starts_with("around") &&
          (endsWord(around, 6) || (around.starts_with("arounds") && endsWord(around, 7)))
        ) {
          return true;
        }
      }
    }
    return false;
  }

  inline bool NamesAnIssue(
    std::string_view text
  )
  {
    for (auto start = text.find("https://"); start != std::string_view::npos; start = text.find("https://")) {
      text.remove_prefix(start + 8);
      const auto url = text.substr(0, text.find_first_of(" \t\r\n)>]"));
      for (const std::string_view kind : {"/issues/", "/pull/", "/work_items/", "/merge_requests/"}) {
        for (auto at = url.find(kind); at != std::string_view::npos; at = url.find(kind, at + 1)) {
          const auto number = at + kind.size();
          if (number < url.size() && AsciiDigit(url[number])) {
            return true;
          }
        }
      }
    }
    return false;
  }

  inline bool CommentNamesNearbyIssue(
    const auto& comments,
    std::size_t at
  )
  {
    auto from = at;
    auto to = at + 1;
    while (from > 0 && comments[from - 1].standalone && comments[from - 1].line + 1 == comments[from].line) {
      --from;
    }
    while (to < comments.size() && comments[to].standalone && comments[to - 1].line + 1 == comments[to].line) {
      ++to;
    }
    return std::any_of(
      comments.begin() + static_cast<std::ptrdiff_t>(from),
      comments.begin() + static_cast<std::ptrdiff_t>(to),
      [](const auto& comment) {
      return NamesAnIssue(comment.text);
    }
    );
  }
} // namespace architecture_check
