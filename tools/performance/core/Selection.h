// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <optional>

namespace scfa::performance
{
  inline constexpr std::uint64_t kMaxPeaksPerMetric = 10;

  struct Selection
  {
    std::optional<std::uint64_t> session;
    std::optional<std::uint64_t> segment;
    std::optional<std::int64_t> fromTick;
    std::optional<std::int64_t> toTick;
    std::optional<std::uint64_t> fromSequence;
    std::optional<std::uint64_t> toSequence;
    std::optional<std::uint64_t> inputId;
    std::uint64_t limit = 0;
    std::uint64_t peakCount = 0;
    std::uint64_t cameraBinUnits = 0;
    bool menu = false;
    bool frameStages = false;

    [[nodiscard]] bool IncludesContext(std::uint64_t sequence, std::optional<std::uint64_t> gameSession) const;
    [[nodiscard]] bool IncludesTick(std::optional<std::int64_t> tick) const;
  };
} // namespace scfa::performance
