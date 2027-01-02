// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include "moho/telemetry/core/reading/ReadingAnonymization.h"

#include <algorithm>
#include <cstddef>
#include <string>

namespace moho::perfpanel
{
  namespace
  {
    Reading Anonymized(
      const Reading& input
    )
    {
      Reading copy = input;
      const auto& players = input.scene.players;
      const auto alias = [](std::size_t index) {
        return "player " + std::to_string(index + 1);
      };
      const auto reference = [&](const std::string& name) -> std::string {
        const auto first = std::ranges::find(players, name, &Player::name);
        if (
          name.empty() || first == players.end() ||
          std::ranges::find(first + 1, players.end(), name, &Player::name) != players.end()
        ) {
          return {};
        }
        return alias(static_cast<std::size_t>(first - players.begin()));
      };
      for (std::size_t i = 0; i < players.size(); ++i) {
        copy.scene.players[i].name = alias(i);
      }
      copy.scene.net.waitsFor = reference(input.scene.net.waitsFor);
      copy.scene.net.last.waitsFor = reference(input.scene.net.last.waitsFor);
      return copy;
    }
  } // namespace

  Reading AnonymizePerformanceReading(
    const Reading& reading
  )
  {
    return Anonymized(reading);
  }
} // namespace moho::perfpanel
