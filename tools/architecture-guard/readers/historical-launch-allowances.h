// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads allowance lists from Git snapshots made before they moved to declarations.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code
#pragma once

#include "launch-allowances.h"

namespace architecture_check
{
  /** Imports historical snapshots from before the launch checks used the declaration file. */
  inline std::vector<LaunchAllowance> ReadLegacyLaunchList(
    const std::string& file,
    const std::string& text,
    const std::string_view name,
    const bool keepsOperands
  )
  {
    const auto cpp = ReadCpp(file, text, CppDetail::Tokens);
    const auto tokens = std::span(cpp.tokens);
    for (std::size_t at = 0; at + 1 < tokens.size(); ++at) {
      if (tokens[at].text != name) {
        continue;
      }
      std::size_t open = at + 1;
      if (open + 2 < tokens.size() && tokens[open].text == "[" && tokens[open + 1].text == "]") {
        open += 2;
      }
      if (tokens[open].text != "{") {
        continue;
      }
      std::vector<LaunchAllowance> rows;
      unsigned depth = 1;
      for (const auto& token : tokens.subspan(open + 1)) {
        if (token.text == "{") {
          if (++depth == 2) {
            rows.push_back({{}, {}, token.line});
          }
        } else if (token.text == "}") {
          if (depth == 2 && rows.back().file.empty()) {
            break;
          }
          if (--depth == 0) {
            return rows;
          }
        } else if (depth >= 2 && token.text.starts_with('"') && token.text.ends_with('"')) {
          const auto literal = token.text.substr(1, token.text.size() - 2);
          if (rows.back().file.empty()) {
            rows.back().file = literal;
          } else if (keepsOperands) {
            rows.back().operands.emplace_back(literal);
          }
        } else if (token.text != ",") {
          break;
        }
      }
    }
    throw std::runtime_error(file + ": cannot read the historical allowance declaration " + std::string(name));
  }

  inline LaunchAllowanceLists HistoricalLaunchAllowances(
    const Texts& texts
  )
  {
    if (const auto declared = texts.find(kLaunchAllowanceFile); declared != texts.end()) {
      return ReadLaunchAllowances(declared->second);
    }
    constexpr auto entry = "tests/launch/EntryRules.cpp";
    constexpr auto script = "tests/launch/ScriptRules.cpp";
    return {
      {"kBuildThemselves", ReadLegacyLaunchList(entry, texts.at(entry), "kBuildThemselves", false)},
      {"kStillThere", ReadLegacyLaunchList(script, texts.at(script), "kStillThere", true)},
      {"kShortLists", ReadLegacyLaunchList(script, texts.at(script), "kShortLists", true)}
    };
  }
} // namespace architecture_check
