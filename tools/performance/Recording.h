// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <filesystem>
#include <iosfwd>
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

  /** Read one game's PR01 or preview JSONL performance recording and emit the selected records and a recovery summary.
   * `folder` is the recording's own folder: a stored companion replay name is observed beside it, without
   * reading the sibling's content. An empty `folder` means the caller gave no recording location, so no
   * sibling is looked for: the companion observation stays `null` (the stored name stays in the replay
   * reference) and in particular the working directory is not searched; pass `.` to look there.
   */
  void Inspect(
    std::istream& input,
    std::ostream& output,
    const Selection& selection,
    const std::filesystem::path& folder = {}
  );
} // namespace scfa::performance
