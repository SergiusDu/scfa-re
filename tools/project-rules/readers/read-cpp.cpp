// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Cuts C++ into its names, in one pass. Comments, texts and characters are passed by, so that a rule never takes a word
// about something for the thing itself.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "read-build-text.h"

#include <algorithm>
#include <array>
#include <optional>

namespace architecture_check
{
  namespace
  {
    bool IsOfAName(
      const char c
    )
    {
      return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
    }

    /** Behind the text or character that begins with the mark at `at`. */
    std::size_t EndOfText(
      const std::string_view text,
      std::size_t at
    )
    {
      const char mark = text[at];
      for (++at; at < text.size() && text[at] != mark && text[at] != '\n'; ++at) {
        at += text[at] == '\\' ? 1 : 0;
      }
      return std::min(at + 1, text.size());
    }

    /** Behind the raw text whose first quote stands at `at`: R"mark( ... )mark". */
    std::size_t EndOfRawText(
      const std::string_view text,
      const std::size_t at
    )
    {
      const std::size_t open = text.find('(', at);
      if (open == std::string_view::npos) {
        return text.size();
      }
      const std::string close = ")" + std::string(text.substr(at + 1, open - at - 1)) + "\"";
      const std::size_t end = text.find(close, open);
      return end == std::string_view::npos ? text.size() : end + close.size();
    }

    /** Behind what begins with `mark`: up to `end`, or the whole rest. */
    std::size_t Behind(
      const std::string_view text,
      const std::size_t at,
      const std::string_view end
    )
    {
      const std::size_t found = text.find(end, at);
      return found == std::string_view::npos ? text.size() : found + end.size();
    }

    std::size_t SkipDirectiveSpace(
      std::string_view text,
      std::size_t at
    )
    {
      while (at < text.size()) {
        const std::string_view rest = text.substr(at);
        if (rest.starts_with("\\\n")) {
          at += 2;
        } else if (rest.starts_with("/*")) {
          at = Behind(text, at + 2, "*/");
        } else if (std::string_view(" \t\v\f\r").contains(text[at])) {
          ++at;
        } else {
          break;
        }
      }
      return at;
    }

    struct Header
    {
      std::string_view path;
      bool quoted = false;
    };

    /** The literal header behind the space at `at`; a macro in its place has no path. */
    Header HeaderAt(
      std::string_view text,
      std::size_t at
    )
    {
      at = SkipDirectiveSpace(text, at);
      if (at == text.size() || (text[at] != '<' && text[at] != '"')) {
        return {};
      }
      const bool quoted = text[at] == '"';
      const auto end = text.find(quoted ? '"' : '>', at + 1);
      const auto path = end == std::string_view::npos ? std::string_view{} : text.substr(at + 1, end - at - 1);
      return {path.contains('\n') ? std::string_view{} : path, quoted};
    }

    /** An include directive may name a literal header or a macro. */
    std::optional<Header> HeaderAfter(
      std::string_view text,
      std::size_t at
    )
    {
      at = SkipDirectiveSpace(text, at);
      std::array<char, std::string_view("include_next").size()> word{};
      std::size_t size = 0;
      while (at < text.size()) {
        if (text.substr(at).starts_with("\\\n")) {
          at += 2;
        } else if (!IsOfAName(text[at])) {
          break;
        } else if (size == word.size()) {
          return std::nullopt;
        } else {
          word[size++] = text[at++];
        }
      }
      const std::string_view directive(word.data(), size);
      if (directive != "include" && directive != "include_next" && directive != "import") {
        return std::nullopt;
      }
      return HeaderAt(text, at);
    }

    void HeaderNames(
      std::string_view path,
      int line,
      std::vector<Name>& names
    )
    {
      for (std::size_t at = 0; at < path.size();) {
        if (!IsOfAName(path[at])) {
          ++at;
          continue;
        }
        const auto begin = at++;
        while (at < path.size() && IsOfAName(path[at])) {
          ++at;
        }
        names.push_back({path.substr(begin, at - begin), line});
      }
    }
  } // namespace

  CppFile ReadCpp(
    const std::string_view file,
    const std::string_view text,
    const CppDetail detail
  )
  {
    CppFile facts{file, {}, {}, {}, {}, {}};
    int line = 1;
    bool first = true;
    for (std::size_t at = text.starts_with("\xef\xbb\xbf") ? 3 : 0; at < text.size();) {
      const std::size_t begin = at;
      const std::string_view rest = text.substr(at);
      bool token = false;
      if (rest.starts_with("//")) {
        for (at = text.find('\n', at); at < text.size() && text[at - 1] == '\\'; at = text.find('\n', at + 1)) {}
        at = std::min(at, text.size());
      } else if (rest.starts_with("/*")) {
        at = Behind(text, at + 2, "*/");
      } else if (rest.starts_with("\\\n")) {
        at += 2;
        ++line;
        continue;
      } else if (std::string_view(" \t\n\v\f\r").contains(text[at])) {
        ++at;
      } else if (first && (text[at] == '#' || rest.starts_with("%:"))) {
        const auto header = HeaderAfter(text, at + (text[at] == '#' ? 1 : 2));
        if (header && !header->path.empty()) {
          const auto open = static_cast<std::size_t>(header->path.data() - text.data());
          const int headerLine = line + static_cast<int>(std::ranges::count(text.substr(at, open - at), '\n'));
          facts.includes.push_back({header->path, headerLine, header->quoted});
          if (detail != CppDetail::Includes) {
            HeaderNames(header->path, headerLine, facts.names);
          }
          at = open + header->path.size() + 1;
        } else {
          if (header) {
            facts.includes.push_back({{}, line, false});
          }
          ++at;
        }
        first = false;
      } else if (text[at] == '"' || text[at] == '\'') {
        at = EndOfText(text, at);
        first = false;
        token = true;
      } else if (IsOfAName(text[at])) {
        const bool number = text[at] >= '0' && text[at] <= '9';
        while (at < text.size() && (IsOfAName(text[at]) || (number && text[at] == '\''))) { // 1'000'000
          ++at;
        }
        const std::string_view name = text.substr(begin, at - begin);
        if (at < text.size() && text[at] == '"' && name.ends_with('R') && name.size() <= 3) {
          at = EndOfRawText(text, at);
        } else if (detail != CppDetail::Includes) {
          facts.names.push_back({name, line});
        } else if (name == "__has_include" || name == "__has_include_next") {
          const auto open = SkipDirectiveSpace(text, at);
          const auto header = open < text.size() && text[open] == '(' ? HeaderAt(text, open + 1) : Header{};
          if (!header.path.empty()) {
            facts.includes.push_back({header.path, line, header.quoted});
            at = static_cast<std::size_t>(header.path.data() - text.data()) + header.path.size() + 1;
          }
        }
        first = false;
        token = true;
      } else {
        ++at;
        first = false;
        token = true;
      }
      if (token && detail == CppDetail::Tokens) {
        facts.tokens.push_back({text.substr(begin, at - begin), line});
      }
      const int newlines = static_cast<int>(std::ranges::count(text.substr(begin, at - begin), '\n'));
      line += newlines;
      if (newlines != 0) {
        first = text[at - 1] == '\n' || rest.starts_with("/*");
      }
    }
    return facts;
  }
} // namespace architecture_check
