// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// How the checks themselves read: by words, never by a regular expression.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "checks.h"

#include <set>

namespace architecture_check
{
  namespace
  {
    bool IsRegexApi(
      const std::string_view name
    )
    {
      static const std::set<std::string_view> names{
        "RE2",
        "basic_regex",
        "cmatch",
        "ctre",
        "match_results",
        "regcomp",
        "regexec",
        "regfree",
        "regerror",
        "regex",
        "regex_constants",
        "regex_error",
        "regex_iterator",
        "regex_match",
        "regex_replace",
        "regex_search",
        "regex_token_iterator",
        "regex_traits",
        "cregex_iterator",
        "cregex_token_iterator",
        "smatch",
        "sregex_iterator",
        "sregex_token_iterator",
        "wcmatch",
        "wcregex_iterator",
        "wcregex_token_iterator",
        "wregex",
        "wsmatch",
        "wsregex_iterator",
        "wsregex_token_iterator",
        "pcre",
        "pcre2"
      };
      return names.contains(name) || name.starts_with("pcre_") || name.starts_with("pcre2_");
    }
  } // namespace

  void CheckRegex::Judge(
    const CppFile& file,
    Faults& faults
  )
  {
    int last = 0; // one fault for a line, however many names it has
    for (const Name& name : file.names) {
      if (name.line == last || !IsRegexApi(name.text)) {
        continue;
      }
      last = name.line;
      faults.push_back(
        {std::string(id),
         std::string(file.path),
         name.line,
         "regex",
         std::string(name.text) + " in a check",
         "Look at the words that the reader of this kind of file gives (read-build-text.h)"}
      );
    }
  }
} // namespace architecture_check
