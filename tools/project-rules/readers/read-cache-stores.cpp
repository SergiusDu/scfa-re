// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Decodes the rows of the cache inventory and records their source positions.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "read-cache-stores.h"

#include <algorithm>
#include <charconv>
#include <ranges>

namespace architecture_check
{
  namespace
  {
    std::optional<int> ReadMegabytes(
      std::string_view text
    )
    {
      if (text.empty() || !AsciiDigit(text.front())) {
        return std::nullopt;
      }
      int value = 0;
      const char* const endOfText = text.data() + text.size();
      const auto [end, error] = std::from_chars(text.data(), endOfText, value);
      if (error != std::errc{} || end != endOfText) {
        return std::nullopt;
      }
      return value;
    }

    bool SmallLetterDigitOrHyphen(
      char c
    )
    {
      return (c >= 'a' && c <= 'z') || AsciiDigit(c) || c == '-';
    }

    bool NamesWorkflow(
      std::string_view file
    )
    {
      const auto stem = file.substr(0, file.rfind('.'));
      return !stem.empty() && std::ranges::all_of(stem, SmallLetterDigitOrHyphen) &&
        (file.ends_with(".yml") || file.ends_with(".yaml"));
    }

    /** `<prefix> WRITER <workflow>... MOST <MB> [NEWEST_OF <expression> [TWICE <MB>]]`, in this order. */
    std::optional<WorkflowCacheStore> ReadStore(
      std::span<const Word> words
    )
    {
      if (words.size() < 5 || words[1].text != "WRITER") {
        return std::nullopt;
      }
      const std::string& prefix = words[0].text;
      if (prefix.size() < 2 || !prefix.ends_with('-') || !std::ranges::all_of(prefix, SmallLetterDigitOrHyphen)) {
        return std::nullopt;
      }
      WorkflowCacheStore store{prefix, {}, 0, false, std::nullopt};
      std::size_t at = 2;
      for (; at < words.size() && words[at].text != "MOST"; ++at) {
        if (!NamesWorkflow(words[at].text) || std::ranges::contains(store.writers, words[at].text)) {
          return std::nullopt;
        }
        store.writers.push_back(words[at].text);
      }
      const auto megabytes = at + 1 < words.size() ? ReadMegabytes(words[at + 1].text) : std::nullopt;
      if (store.writers.empty() || megabytes.value_or(0) == 0) {
        return std::nullopt;
      }
      store.megabytes = *megabytes;
      const auto end = words.subspan(at + 2);
      if (end.empty()) {
        return store;
      }
      // An expression that begins otherwise matches no key of this row, and nothing would ever be deleted.
      if (end.size() < 2 || end[0].text != "NEWEST_OF" || !end[1].text.starts_with('^' + prefix)) {
        return std::nullopt;
      }
      store.replaced = true;
      if (end.size() == 2) {
        return store;
      }
      store.twice = end.size() == 4 && end[2].text == "TWICE" ? ReadMegabytes(end[3].text) : std::nullopt;
      return store.twice ? std::optional(store) : std::nullopt;
    }
  } // namespace

  std::vector<WorkflowCacheStoreRow> ReadCacheStores(
    std::span<const Command> commands
  )
  {
    std::vector<WorkflowCacheStoreRow> rows;
    rows.reserve(commands.size());
    for (const auto& command : commands) {
      const bool isRow = command.name == "scfa_cache_kind" && command.function.empty();
      rows.push_back({command.line, Line(command), isRow ? ReadStore(command.words) : std::nullopt});
    }
    return rows;
  }

  std::vector<std::string> ReadCacheLineEndings(
    std::string_view text
  )
  {
    std::vector<std::string> paths;
    constexpr std::string_view attributes = " text eol=lf";
    for (const auto range : std::views::split(text, '\n')) {
      const std::string_view row(range);
      if (!row.starts_with('#') && row.ends_with(attributes)) {
        paths.emplace_back(row.substr(0, row.size() - attributes.size()));
      }
    }
    return paths;
  }
} // namespace architecture_check
