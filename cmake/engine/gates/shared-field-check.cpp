// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Checks that game code writes shared simulation fields through the synchronized helper.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "shared-field-check.h"

#include <format>
#include <array>
#include <algorithm>

namespace scfa::gates::shared_fields
{
  namespace
  {
    constexpr auto kFields = std::to_array<std::string_view>(
      {"mUnitStates", "mUsingAltFootprint", "mUsingAltFootprintSecondary"}
    );

    bool IsDeclaration(std::string_view line)
    {
      auto type = source::TakeIdentifier(line);
      while (type == "static" || type == "inline" || type == "constexpr") {
        type = source::TakeIdentifier(line);
      }
      if (type.empty()) {
        return false;
      }
      constexpr std::string_view typeCharacters = "_abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:<>";
      line.remove_prefix(std::min(line.find_first_not_of(typeCharacters), line.size()));
      const auto field = source::TakeIdentifier(line);
      line = source::LeftTrimmed(line);
      return std::ranges::contains(kFields, field) && !line.empty() &&
        (line.starts_with('{') || line.starts_with(';') || (line.starts_with('=') && !line.starts_with("==")));
    }

    std::optional<std::string> Refuses(std::string_view line)
    {
      auto code = line.substr(0, line.find("//"));
      if (!(code.contains("mUnitStates") || code.contains("mUsingAltFootprint")) || code.contains("SIM_SharedWrite") ||
          IsDeclaration(code)) {
        return std::nullopt;
      }
      constexpr auto writes = std::to_array<std::string_view>({"|=", "&=", "^=", "+=", "-=", "<<=", ">>=", "++", "--"});
      bool prefix = false;
      while (!(code = source::LeftTrimmed(code)).empty()) {
        if (code.starts_with("++") || code.starts_with("--")) {
          code.remove_prefix(2);
          prefix = true;
          continue;
        }
        const auto word = source::TakeIdentifier(code);
        if (word.empty()) {
          prefix = prefix && std::string_view(">().-[]").contains(code.front());
          code.remove_prefix(1);
          continue;
        }
        if (!std::ranges::contains(kFields, word)) {
          continue;
        }
        const auto tail = source::LeftTrimmed(code);
        if (prefix || (tail.starts_with('=') && !tail.starts_with("==")) ||
            std::ranges::any_of(writes, [tail](auto op) { return tail.starts_with(op); })) {
          return std::format(
            "writes {} directly; sim workers read it while path searches run ahead: use SIM_SharedWrite(field, value) "
            "(src/moho/sim/SimSharedField.h)", word
          );
        }
      }
      return std::nullopt;
    }
  } // namespace

  const source::LineRule& Rule()
  {
    static const source::LineRule rule{
      .folders = {"src/moho"},
      .covers =
        [](std::string_view path) {
      return path.starts_with("src/moho/") && path != "src/moho/sim/SimSharedField.h" &&
        source::EndsWithOneOf(path, {".cpp", ".h", ".inl"});
    },
      .refuses = Refuses,
      .planted = "unit->mUnitVarDat.mUnitStates |= bit;",
    };
    return rule;
  }
} // namespace scfa::gates::shared_fields
