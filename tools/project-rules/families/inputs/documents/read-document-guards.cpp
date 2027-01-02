// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Reads guard text and GoogleTest declarations from their language's words.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "read-document-guards.h"

#include "../../../readers/read-build-text.h"

#include <algorithm>
#include <span>

namespace architecture_check
{
  namespace
  {
    void Mentioned(
      std::string_view text,
      GuardSource& guard
    )
    {
      constexpr std::string_view prefix = "docs/rules/";
      for (auto at = text.find(prefix); at != std::string_view::npos; at = text.find(prefix, at + prefix.size())) {
        auto path = text.substr(at);
        const auto stop = path.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-._/");
        path = path.substr(0, stop);
        if (path.ends_with(".md")) {
          guard.rulePaths.emplace_back(path);
        }
      }
    }

    void ReadCppTests(
      std::span<const Name> tokens,
      GuardSource& guard
    )
    {
      for (std::size_t at = 0; at + 6 < tokens.size(); ++at) {
        if (
          tokens[at].text != "TEST" || tokens[at + 1].text != "(" || tokens[at + 3].text != "," ||
          tokens[at + 5].text != ")" || tokens[at + 6].text != "{"
        ) {
          continue;
        }
        const auto name = std::string(tokens[at + 2].text) + '.' + std::string(tokens[at + 4].text);
        auto& test = guard.tests.emplace_back(GuardTest{name, tokens[at + 5].line, false, false});
        at += 7;
        int depth = 1;
        for (; at < tokens.size() && depth > 0; ++at) {
          const auto word = tokens[at].text;
          depth += (word == "{") - (word == "}");
          if (at + 1 >= tokens.size() || tokens[at + 1].text != "(") {
            continue;
          }
          test.expectsClean |= word == "ExpectKept";
          if (word == "EXPECT_TRUE" && at + 6 < tokens.size()) {
            test.expectsClean |= tokens[at + 2].text == "breaches" && tokens[at + 3].text == "." &&
              tokens[at + 4].text == "empty" && tokens[at + 5].text == "(" && tokens[at + 6].text == ")";
          }
          test.plantsBreach |= word.starts_with("ExpectFound") || word == "ExpectEveryWordCounts" ||
            word == "ExpectEveryOrderCounts" || word == "ExpectEachIsFound";
        }
        --at;
      }
    }
  } // namespace

  GuardSource ReadDocumentGuard(
    std::string_view path,
    std::string_view text
  )
  {
    GuardSource guard{std::string(path), {}, {}};
    const bool launchTest = path.starts_with("tests/launch/") && path.ends_with(".cpp");
    if (!launchTest && !text.contains("docs/rules/")) {
      return guard;
    }
    if (path.ends_with(".cpp") || path.ends_with(".h")) {
      const auto cpp = ReadCpp(path, text, CppDetail::Tokens);
      for (const auto& token : cpp.tokens) {
        Mentioned(token.text, guard);
      }
      if (launchTest) {
        ReadCppTests(cpp.tokens, guard);
      }
    } else if (path.ends_with(".cmake")) {
      for (const auto& command : ReadCMake(std::string(path), std::string(text))) {
        for (const auto& word : command.words) {
          Mentioned(word.text, guard);
        }
      }
    } else {
      while (!text.empty()) {
        const auto end = text.find('\n');
        const auto line = text.substr(0, end);
        const auto code = line.substr(std::min(line.find_first_not_of(" \t"), line.size()));
        if (!code.starts_with('#') && !code.starts_with("//") && !code.starts_with('*') && !code.starts_with("/*")) {
          Mentioned(code, guard);
        }
        text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
      }
    }
    return guard;
  }
} // namespace architecture_check
