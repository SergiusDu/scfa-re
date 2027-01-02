// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// C++ names and literal includes, in source order.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../core/rule.h"

#include <string_view>
#include <type_traits>
#include <vector>

namespace architecture_check
{
  struct Name
  {
    std::string_view text;
    int line;
  };

  // Every word of every file is one. With a text of its own, each could cost an allocation.
  static_assert(
    std::is_trivially_copyable_v<Name> && sizeof(Name) <= 2 * sizeof(std::string_view),
    "a word of a C++ file is a range of its text and a line. Keep what else a rule needs in an array beside it. "
    "See docs/rules/code-is-laid-out-by-its-data.md"
  );

  struct CppInclude
  {
    std::string_view path;
    int line;
    bool quoted;
  };

  struct RuleTest
  {
    std::string_view rule;
    int line;
    bool breach;
  };

  struct CppFile
  {
    using Scope = FileScope;

    std::string_view path;
    std::vector<Name> names;
    std::vector<CppInclude> includes;
    std::vector<RuleTest> ruleTests;
    std::vector<Name> tokens;                    ///< The spelling of each source token, when requested.
    std::vector<Name> types;                     ///< Namespace-scope declarations used by the build's layer check.
    std::vector<Name> mutableNamespaceObjects{}; ///< Objects with writable namespace storage.
    std::vector<Name> restricted{};              ///< Process calls or mutable static storage.
    std::vector<Name> ruleIds{};                 ///< Literal IDs declared by rule definitions.
    std::vector<Name> earlyReturns{};            ///< Returns from test bodies before their proof.
  };

  enum class CppDetail
  {
    Includes, ///< The headers alone, those that __has_include asks for too.
    Names,
    Tokens
  };
} // namespace architecture_check
