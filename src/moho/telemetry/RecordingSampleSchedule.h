// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

namespace moho::perfpanel
{
  class RecordingSampleRate
  {
  public:
    static constexpr std::uint32_t kFullPercent = 100;

    constexpr RecordingSampleRate() noexcept = default;

    [[nodiscard]] static constexpr std::optional<RecordingSampleRate> ParsePercent(
      const std::string_view text
    ) noexcept
    {
      std::uint32_t value = 0;
      for (const char character : text) {
        if (character < '0' || character > '9') {
          return std::nullopt;
        }
        value = value * 10 + static_cast<std::uint32_t>(character - '0');
        if (value > kFullPercent) {
          return std::nullopt;
        }
      }
      return value > 0 ? std::optional(RecordingSampleRate(value)) : std::nullopt;
    }

    [[nodiscard]] constexpr std::uint32_t Percent() const noexcept
    {
      return mPercent;
    }

  private:
    constexpr explicit RecordingSampleRate(
      const std::uint32_t percent
    ) noexcept
      : mPercent(percent)
    {}

    std::uint32_t mPercent = kFullPercent;
  };

  class RecordingSampleSchedule
  {
  public:
    static constexpr std::uint32_t kTraceDrainMilliseconds = 500;
    static constexpr double kTraceDrainSeconds = kTraceDrainMilliseconds / 1000.0;

    struct Decision
    {
      bool drainTrace = false;
      bool collectMetrics = false;
    };

    constexpr void Reset(
      const RecordingSampleRate rate = {}
    ) noexcept
    {
      *this = {};
      mRate = rate;
    }

    [[nodiscard]] constexpr Decision Plan(
      const double now,
      const bool terminal = false
    ) const noexcept
    {
      if (!mStarted || terminal) {
        return {true, true};
      }
      if (now - mLastTrace < kTraceDrainSeconds) {
        return {};
      }
      return {true, mProgress + mRate.Percent() >= RecordingSampleRate::kFullPercent};
    }

    /** Advances on each attempted trace to keep the cadence under writer load. */
    constexpr void CompleteAttempt(
      const double now,
      const Decision decision
    ) noexcept
    {
      if (!decision.drainTrace) {
        return;
      }
      if (mStarted) {
        mProgress = (mProgress + mRate.Percent()) % RecordingSampleRate::kFullPercent;
      }
      mLastTrace = now;
      mStarted = true;
    }

    constexpr void Restart() noexcept
    {
      mProgress = 0;
      mStarted = false;
    }

  private:
    double mLastTrace = 0.0;
    RecordingSampleRate mRate{};
    std::uint32_t mProgress = 0;
    bool mStarted = false;
  };
} // namespace moho::perfpanel
