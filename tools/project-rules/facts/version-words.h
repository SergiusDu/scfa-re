// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Finds version, commit and digest tokens in scalar or command facts.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "commands.h"

#include <utility>

namespace architecture_check
{
  /** Something in a line that can be a version. */
  struct VersionAt
  {
    std::string value;     ///< `1.2.3` for `1_2_3` too, or a commit, a digest or a month such as may2026
    std::size_t begin = 0; ///< in the line
    std::size_t end = 0;
  };

  /**
   * The versions in a line: numbers with dots between them, three numbers with `_`, eight or more digits of a commit or
   * a digest, and a month with its year. One loop over the characters, as a rule asks this for each line of the
   * project.
   */
  inline std::vector<VersionAt> VersionsIn(
    const std::string_view line
  )
  {
    const auto digit = [](const char c) {
      return c >= '0' && c <= '9';
    };
    const auto low = [](const char c) {
      return c >= 'a' && c <= 'z';
    };
    const auto word = [&](const char c) {
      return digit(c) || low(c) || (c >= 'A' && c <= 'Z');
    };
    std::vector<VersionAt> all;
    for (std::size_t at = 0; at < line.size();) {
      if (!word(line[at])) {
        ++at;
        continue;
      }
      std::size_t end = at;
      bool digits = false;
      bool letters = false;
      bool hex = true;
      while (end < line.size() && word(line[end])) {
        digits |= digit(line[end]);
        letters |= !digit(line[end]);
        hex &= digit(line[end]) || (line[end] >= 'a' && line[end] <= 'f');
        ++end;
      }
      const std::size_t size = end - at;
      if (!digits) {
        at = end;
        continue;
      }
      if (hex && (size == 40 || size == 64 || (letters && size >= 8 && size < 40))) {
        all.push_back({std::string(line.substr(at, size)), at, end});
        at = end;
        continue;
      }
      if (size == 7 && low(line[at]) && low(line[at + 1]) && low(line[at + 2]) && line.substr(at + 3, 2) == "20") {
        all.push_back({std::string(line.substr(at, size)), at, end});
        at = end;
        continue;
      }
      // `v1.2`, `go1.2` and `SDL3-3.4`: the numbers begin at the last letter of the word
      std::size_t begin = end;
      while (begin > at && digit(line[begin - 1])) {
        --begin;
      }
      if (begin == end) {
        at = end;
        continue;
      }
      for (const char between : {'.', '_'}) {
        std::string value(line.substr(begin, end - begin));
        std::size_t last = end;
        std::size_t groups = 1;
        while (last + 1 < line.size() && line[last] == between && digit(line[last + 1])) {
          value += '.';
          for (++last; last < line.size() && digit(line[last]); ++last) {
            value += line[last];
          }
          ++groups;
        }
        if (groups >= (between == '.' ? 2U : 3U)) {
          all.push_back({std::move(value), begin, last});
          end = last;
          break;
        }
      }
      at = end;
    }
    return all;
  }

} // namespace architecture_check
