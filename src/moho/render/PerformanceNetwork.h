// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation: the link of a game over the last seconds, for the performance panel's tab
// Network. Arithmetic alone: PerformancePanel.cpp asks the engine, and only while the panel is open.
// The values it adds up (NetSample, NetReading, Wait) stand with the reading values in
// moho/telemetry/core/reading/PerformanceReadingValues.h, which this header includes.

#include <array>
#include <cstdint>
#include <deque>
#include <span>
#include <string>
#include <vector>

#include "moho/telemetry/core/reading/PerformanceReadingValues.h"

namespace moho
{
  struct SNetlinkPeerInfo;
}

namespace moho::perfpanel
{
  /**
   * What the link to the player `uid` counts, for their row. Never by name: the lobby shortens and changes names, and
   * another player's link may carry this one's. Without a connected link the row keeps "not known".
   */
  void ReadPlayerLink(Player& player, std::span<const SNetlinkPeerInfo> links, std::int64_t uid);

  class NetHistory
  {
  public:
    static constexpr double kBeat = 0.1; ///< a wait is seldom longer than a few of these
    static constexpr std::size_t kColumns = 100;

    /**
     * A sample is due once in each tenth of a second, whenever its first frame comes.
     */
    [[nodiscard]] static bool IsDue(double last, double now);
    void Add(NetSample sample);
    [[nodiscard]] NetReading Read() const;
    void Clear();

  private:
    struct Entry
    {
      NetSample sample;
      bool waited = false;
    };
    std::deque<Entry> mEntries; ///< of the last kColumns tenths of a second
    unsigned mWaits = 0;
    double mWaitedSeconds = 0.0;
    double mWaitSince = 0.0;
    bool mWaiting = false;
    std::string mWaitsFor{};
  };
} // namespace moho::perfpanel
