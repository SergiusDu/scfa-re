// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads once and resolves references against the inventory. Samples take the same path.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "../../build/facts.h"
#include "../../../readers/read-build-text.h"

#include <algorithm>

namespace architecture_check
{
  namespace
  {
    void Inspect(
      CppFile& file
    )
    {
      const auto& tokens = file.tokens;
      for (std::size_t at = 0; at + 2 < tokens.size(); ++at) {
        const auto word = tokens[at].text;
        const auto next = tokens[at + 1].text;
        if ((word == "system" || word == "getenv") && (next == "(" || (at != 0 && tokens[at - 1].text == "::"))) {
          file.restricted.push_back(tokens[at]);
        }
        if (
          (word == "static" || word == "thread_local") && next != "constexpr" && next != "const" && next != "consteval"
        ) {
          const auto tail = std::ranges::find_if(
            tokens.begin() + static_cast<std::ptrdiff_t>(at + 1), tokens.end(), [](const Name& name) {
            return name.text == "(" || name.text == "{" || name.text == "=" || name.text == ";";
          }
          );
          if (tail != tokens.end() && tail->text != "(") {
            file.restricted.push_back(tokens[at]);
          }
        }
        if (word == "extern" || word == "asm" || word == "__asm" || word == "__asm__") {
          file.restricted.push_back(tokens[at]);
        }
        const auto value = tokens[at + 2].text;
        if (word == "id" && next == "=" && value.size() > 2 && value.starts_with('"') && value.ends_with('"')) {
          file.ruleIds.push_back({value.substr(1, value.size() - 2), tokens[at].line});
        }
      }
    }
  } // namespace

  CppFile ReadCheck(
    const std::string& file,
    const std::string& text
  )
  {
    const bool test = IsTest(file) && (text.contains("KeepsRule") || text.contains("RefusedBy"));
    const bool architecture = file.starts_with(kArchitecture);
    const auto detail = test || architecture ? CppDetail::Tokens : CppDetail::Names;
    auto result = ReadCpp(file, text, detail);
    if (test) {
      result.ruleTests = ReadRuleTests(result.tokens, &result.earlyReturns);
    }
    if (architecture) {
      result.types = ReadCppTypes(result.tokens);
      result.mutableNamespaceObjects = ReadMutableNamespaceObjects(result.tokens);
      Inspect(result);
    }
    result.tokens = {};
    return result;
  }

  std::vector<CppFile> ReadChecks(
    const Texts& texts,
    const CheckReader& read
  )
  {
    std::vector<CppFile> result;
    for (const auto& [file, text] : texts) {
      if (IsCheck(file)) {
        result.push_back(read ? read(file, text) : ReadCheck(file, text));
      }
    }
    return result;
  }
} // namespace architecture_check
