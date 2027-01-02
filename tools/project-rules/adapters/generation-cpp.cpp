// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Stores C++ facts as offsets into their source so cached facts need no tokenizer.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "findings-between-checks.h"
#include "../families/build/facts.h"

namespace architecture_check
{
  namespace
  {
    enum TokenGroup : std::size_t
    {
      Names,
      Includes,
      Tests,
      Types,
      Restricted,
      RuleIds,
      EarlyReturns,
      MutableNamespaceObjects
    };

    CppTokens StoreCpp(
      const CppFile& file,
      std::string_view source
    )
    {
      CppTokens stored;
      const auto put = [&](TokenGroup group, std::string_view word, int line, bool flag = false) {
        const auto at = word.empty() ? 0 : static_cast<std::size_t>(word.data() - source.data());
        stored[group].push_back({at, word.size(), line, flag});
      };
      for (const auto& name : file.names) {
        put(Names, name.text, name.line);
      }
      for (const auto& include : file.includes) {
        put(Includes, include.path, include.line, include.quoted);
      }
      for (const auto& test : file.ruleTests) {
        put(Tests, test.rule, test.line, test.breach);
      }
      for (const auto& type : file.types) {
        put(Types, type.text, type.line);
      }
      for (const auto& token : file.restricted) {
        put(Restricted, token.text, token.line);
      }
      for (const auto& token : file.ruleIds) {
        put(RuleIds, token.text, token.line);
      }
      for (const auto& token : file.earlyReturns) {
        put(EarlyReturns, token.text, token.line);
      }
      for (const auto& object : file.mutableNamespaceObjects) {
        put(MutableNamespaceObjects, object.text, object.line);
      }
      return stored;
    }

    std::optional<CppFile> LoadCpp(
      const CppTokens& stored,
      std::string_view file,
      std::string_view source
    )
    {
      CppFile result{file, {}, {}, {}, {}, {}};
      const auto load = [&](TokenGroup group, auto& output, const auto& make) {
        output.reserve(stored[group].size());
        for (const auto& token : stored[group]) {
          if (token.begin > source.size() || token.size > source.size() - token.begin) {
            return false;
          }
          output.push_back(make(source.substr(token.begin, token.size), token));
        }
        return true;
      };
      const auto name = [](auto word, const auto& token) {
        return Name{word, token.line};
      };
      if (
        !load(Names, result.names, name) || !load(Types, result.types, name) ||
        !load(Restricted, result.restricted, name) || !load(RuleIds, result.ruleIds, name) ||
        !load(EarlyReturns, result.earlyReturns, name) ||
        !load(MutableNamespaceObjects, result.mutableNamespaceObjects, name) ||
        !load(
          Includes,
          result.includes,
          [](auto word, const auto& token) {
        return CppInclude{word, token.line, token.flag};
      }
        ) ||
        !load(Tests, result.ruleTests, [](auto word, const auto& token) {
        return RuleTest{word, token.line, token.flag};
      })
      ) {
        return std::nullopt;
      }
      return result;
    }
  } // namespace

  CppFile Generation::Cpp(
    const std::string& name,
    const std::string& text
  )
  {
    if (store_.empty()) {
      return ReadCheck(name, text);
    }
    auto& saved = data_.sources.at(name);
    auto& cached = saved.cpp;
    if (cached) {
      if (auto facts = LoadCpp(*cached, name, text)) {
        return std::move(*facts);
      }
    }
    auto facts = ReadCheck(name, text);
    cached = StoreCpp(facts, text);
    saved.encoded = {};
    dirty_ = true;
    return facts;
  }
} // namespace architecture_check
