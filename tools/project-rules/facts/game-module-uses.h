// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// What a source uses of the game's modules whose borders are guarded: headers, and calls for native input.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#modules-of-the-game
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace architecture_check
{
  inline constexpr std::string_view kEngineSources = "src/";
  inline constexpr std::string_view kSharedInput = "src/input/";
  inline constexpr std::string_view kTelemetry = "src/moho/telemetry/";
  inline constexpr std::string_view kTelemetryAnalysis = "tools/performance/";

  enum class GameModuleUseKind : std::uint8_t
  {
    QuotedInclude,
    AngledInclude,
    NativeInputName
  };

  struct GameModuleUse
  {
    std::uint32_t begin = 0; ///< of its word in GameModuleUses::words
    std::uint32_t size = 0;
    std::uint32_t line = 0;
    GameModuleUseKind kind = GameModuleUseKind::QuotedInclude;
  };

  /** Most of some thousand sources have none. The words of a file share one text, and a source without a use has no
   * row. */
  struct GameModuleUses
  {
    std::string words;
    std::vector<GameModuleUse> rows;

    std::string_view WordOf(
      const GameModuleUse& row
    ) const
    {
      return std::string_view(words).substr(row.begin, row.size);
    }
  };
} // namespace architecture_check
