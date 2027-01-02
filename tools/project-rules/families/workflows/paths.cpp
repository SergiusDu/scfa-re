// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Matches GitHub Actions path patterns against repository-relative file names.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "paths.h"

namespace architecture_check
{
  namespace
  {
    bool ClassContains(
      std::string_view members,
      char value
    )
    {
      for (std::size_t at = 0; at < members.size(); ++at) {
        if (at + 2 < members.size() && members[at + 1] == '-') {
          if (value >= members[at] && value <= members[at + 2]) {
            return true;
          }
          at += 2;
        } else if (value == members[at]) {
          return true;
        }
      }
      return false;
    }

    bool MatchesPath(
      std::string_view pattern,
      std::string_view path
    )
    {
      const auto special = pattern.find_first_of("*[?+\\");
      if (special == pattern.npos) {
        return path == pattern;
      }
      if (pattern.substr(special) == "**") {
        return path.starts_with(pattern.substr(0, special));
      }
      // Each column is a possible end of the path prefix after one pattern element.
      std::vector<unsigned char> current(path.size() + 1, 0);
      std::vector<unsigned char> next(current.size(), 0);
      current.front() = 1;
      while (!pattern.empty()) {
        std::ranges::fill(next, 0);
        if (pattern.starts_with('*')) {
          const bool acrossFolders = pattern.starts_with("**");
          const bool folderPrefix = pattern.starts_with("**/");
          bool reachable = false;
          next.front() = current.front();
          for (std::size_t end = 1; end <= path.size(); ++end) {
            reachable = current[end - 1] || reachable;
            if (!acrossFolders && path[end - 1] == '/') {
              reachable = false;
            }
            next[end] = current[end] || (reachable && (!folderPrefix || path[end - 1] == '/'));
          }
          pattern.remove_prefix(folderPrefix ? 3 : (acrossFolders ? 2 : 1));
        } else {
          const auto closing = pattern.starts_with('[') ? pattern.find(']') : pattern.npos;
          const auto members = closing == pattern.npos ? std::string_view{} : pattern.substr(1, closing - 1);
          const bool escaped = pattern.starts_with('\\') && pattern.size() >= 2;
          const char literal = pattern[escaped ? 1 : 0];
          pattern.remove_prefix(closing == pattern.npos ? (escaped ? 2 : 1) : closing + 1);
          const bool optional = pattern.starts_with('?');
          const bool more = pattern.starts_with('+');
          if (optional || more) {
            pattern.remove_prefix(1);
          }
          next.front() = optional && current.front();
          for (std::size_t end = 1; end <= path.size(); ++end) {
            const char c = path[end - 1];
            const bool matches = closing == std::string_view::npos ? c == literal : ClassContains(members, c);
            next[end] = (optional && current[end]) || (matches && (current[end - 1] || (more && next[end - 1])));
          }
        }
        current.swap(next);
      }
      return current.back() != 0;
    }
  } // namespace

  bool WorkflowFilterReaches(
    const WorkflowTrigger& trigger,
    std::string_view path
  )
  {
    if (!trigger.paths) {
      return !trigger.pathsIgnore ||
        std::ranges::none_of(trigger.pathsIgnore->value, [&](const WorkflowScalar& pattern) {
        return MatchesPath(pattern.text, path);
      });
    }
    bool included = false;
    for (const auto& pattern : trigger.paths->value) {
      const std::string_view text = pattern.text;
      const bool excluded = text.starts_with('!');
      if (MatchesPath(text.substr(excluded ? 1 : 0), path)) {
        included = !excluded;
      }
    }
    return included;
  }
} // namespace architecture_check
