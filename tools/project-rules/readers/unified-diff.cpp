// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// What `git diff -M --unified=0` says, and by it the text of a file before the change.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code
#include "unified-diff.h"

#include <charconv>
#include <stdexcept>

namespace architecture_check
{
  namespace
  {
    /** Takes the first line off `text`, without its end. */
    std::string_view TakeLine(
      std::string_view& text
    )
    {
      const auto end = text.find('\n');
      const auto line = text.substr(0, end);
      text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
      return line;
    }

    [[noreturn]] void NotUnderstood(
      const std::string_view line
    )
    {
      throw std::runtime_error("the change has a line that nobody understands: " + std::string(line));
    }

    int TakeNumber(
      std::string_view& text,
      const std::string_view line
    )
    {
      int number = 0;
      const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);
      if (error != std::errc{}) {
        NotUnderstood(line);
      }
      text.remove_prefix(static_cast<std::size_t>(end - text.data()));
      return number;
    }

    /** `-12,3` or `+12`: the first line and how many. */
    std::pair<int, int> TakeSide(
      std::string_view& text,
      const char sign,
      const std::string_view line
    )
    {
      if (!text.starts_with(sign)) {
        NotUnderstood(line);
      }
      text.remove_prefix(1);
      const int first = TakeNumber(text, line);
      int count = 1;
      if (text.starts_with(',')) {
        text.remove_prefix(1);
        count = TakeNumber(text, line);
      }
      if (text.starts_with(' ')) {
        text.remove_prefix(1);
      }
      return {first, count};
    }
  } // namespace

  std::vector<FileDiff> ReadUnifiedDiff(
    std::string_view text
  )
  {
    std::vector<FileDiff> files;
    while (!text.empty()) {
      const auto line = TakeLine(text);
      constexpr std::string_view kHead = "diff --git a/";
      if (line.starts_with(kHead)) {
        // Both names are the same unless lines below say otherwise, so the middle parts them.
        const auto both = line.substr(kHead.size());
        const auto length = both.size() < 3 ? 0 : (both.size() - 3) / 2;
        const auto name = both.substr(0, length);
        const bool same = both.size() == 2 * length + 3 && both.substr(length, 3) == " b/" && both.ends_with(name);
        files.push_back({same ? std::string(name) : "", same ? std::string(name) : "", {}});
        continue;
      }
      if (files.empty() || line.starts_with("diff --git ")) { // a quoted name
        NotUnderstood(line);
      }
      auto& file = files.back();
      if (line.starts_with("new file mode ")) {
        file.from.clear();
      } else if (line.starts_with("deleted file mode ")) {
        file.to.clear();
      } else if (line.starts_with("rename from ")) {
        file.from = line.substr(12);
      } else if (line.starts_with("rename to ")) {
        file.to = line.substr(10);
      } else if (line.starts_with("@@ ")) {
        auto rest = line.substr(3);
        const auto [oldFirst, oldCount] = TakeSide(rest, '-', line);
        const auto [first, count] = TakeSide(rest, '+', line);
        DiffPlace place{count == 0 ? LineRange{first + 1, first} : LineRange{first, first + count - 1}, {}};
        for (int at = 0; at < oldCount; ++at) {
          const auto gone = TakeLine(text);
          if (!gone.starts_with('-')) {
            NotUnderstood(gone);
          }
          place.before.append(gone.substr(1)).push_back('\n');
        }
        const auto withoutEnd = [&] {
          if (!text.starts_with('\\')) {
            return false;
          }
          TakeLine(text);
          return true;
        };
        if (withoutEnd() && !place.before.empty()) {
          place.before.pop_back();
        }
        for (int at = 0; at < count; ++at) {
          if (const auto come = TakeLine(text); !come.starts_with('+')) {
            NotUnderstood(come);
          }
        }
        withoutEnd();
        file.places.push_back(std::move(place));
      } else if (
        !line.starts_with("index ") && !line.starts_with("--- ") && !line.starts_with("+++ ") &&
        !line.starts_with("old mode ") && !line.starts_with("new mode ") && !line.starts_with("similarity index ") &&
        !line.starts_with("dissimilarity index ") && !line.starts_with("Binary files ")
      ) {
        NotUnderstood(line);
      }
    }
    for (const auto& file : files) {
      if (file.from.empty() && file.to.empty()) {
        throw std::runtime_error("the change has a file without a name");
      }
    }
    return files;
  }

  std::string TextBefore(
    std::string_view now,
    const FileDiff& diff
  )
  {
    std::string before;
    int line = 1;
    const auto take = [&](const int upTo, const bool keep) {
      for (; line <= upTo && !now.empty(); ++line) {
        const auto rest = now;
        TakeLine(now);
        if (keep) {
          before.append(rest.substr(0, rest.size() - now.size()));
        }
      }
    };
    for (const auto& place : diff.places) {
      take(place.now.first - 1, true);
      before += place.before;
      take(place.now.last, false);
    }
    return before.append(now);
  }
} // namespace architecture_check
