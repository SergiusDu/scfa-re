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

  /**
   * @brief Offers one scheduled trace per visited 500 ms interval of the bind-relative grid.
   *
   * Time is a steady-clock reading in whole nanoseconds since the steady epoch: the bind, a plan,
   * the completion it leads to and the persisted position of a sample all count the same integer,
   * so no rounding of a floating-point elapsed can place a sample in another interval than the one
   * that was planned. Interval k starts at bind + k * 500 ms. A pass is due in the first pass whose
   * reading stands in an interval that had no scheduled attempt, so a late pass takes its own
   * interval once and the next interval keeps its start; intervals no pass visited are coalesced,
   * never replayed as a burst. The rate counts scheduled attempts since the bind, the first of
   * which always collects metrics. A terminal attempt is separate: it consumes no interval and
   * advances no rate. Before a bind nothing is due, scheduled or terminal: only Restart binds,
   * and only the session adapter observes the clock and calls it.
   */
  class RecordingSampleSchedule
  {
  public:
    /** @brief One steady-clock reading, in nanoseconds since the steady epoch. */
    using SteadyNanoseconds = std::int64_t;

    static constexpr std::uint32_t kTraceDrainMilliseconds = 500;
    static constexpr double kTraceDrainSeconds = kTraceDrainMilliseconds / 1000.0;
    static constexpr SteadyNanoseconds kTraceDrainNanoseconds = 500'000'000;

    struct Decision
    {
      bool drainTrace = false;
      bool collectMetrics = false;
      bool terminal = false;
      /** @brief The interval this offer owns; -1 when nothing is due or the offer is terminal. */
      std::int64_t interval = -1;
      /** @brief The reading that planned this offer; a sample taken for it keeps this moment. */
      SteadyNanoseconds moment = 0;
    };

    constexpr void Reset(
      const RecordingSampleRate rate = {}
    ) noexcept
    {
      *this = {};
      mRate = rate;
    }

    /** @brief Starts a new bind: the grid, the attempt count and the rate begin again at `bind`. */
    constexpr void Restart(
      const SteadyNanoseconds bind
    ) noexcept
    {
      mBind = bind;
      mBound = true;
      mProgress = 0;
      mLastInterval = -1;
    }

    [[nodiscard]] constexpr Decision Plan(
      const SteadyNanoseconds now,
      const bool terminal = false
    ) const noexcept
    {
      if (!mBound) {
        return {};
      }
      if (terminal) {
        return {true, true, true, -1, now};
      }
      const auto interval = IntervalOf(now);
      if (interval < 0 || interval <= mLastInterval) {
        return {};
      }
      const bool collectMetrics = mLastInterval < 0 || mProgress + mRate.Percent() >= RecordingSampleRate::kFullPercent;
      return {true, collectMetrics, false, interval, now};
    }

    /**
     * @brief Consumes the interval the offer itself carries, whenever the caller completes it.
     *
     * The caller completes every drained attempt, kept or refused, so one interval is offered once.
     * Collection may end in a later interval than the plan; the offer still owns its planned
     * interval, so completing it can never consume the interval the collection ended in.
     * Completing no offer, a terminal offer, or an offer whose interval is already consumed
     * changes nothing, and completing never binds an unbound schedule: only Restart binds.
     */
    constexpr void CompleteAttempt(
      const Decision decision
    ) noexcept
    {
      if (!decision.drainTrace || decision.terminal || !mBound) {
        return;
      }
      if (decision.interval < 0 || decision.interval <= mLastInterval) {
        return;
      }
      if (mLastInterval >= 0) {
        mProgress = (mProgress + mRate.Percent()) % RecordingSampleRate::kFullPercent;
      }
      mLastInterval = decision.interval;
    }

  private:
    [[nodiscard]] constexpr std::int64_t IntervalOf(
      const SteadyNanoseconds now
    ) const noexcept
    {
      const SteadyNanoseconds elapsed = now - mBind;
      if (elapsed < 0) {
        return -1;
      }
      return elapsed / kTraceDrainNanoseconds;
    }

    SteadyNanoseconds mBind = 0;
    RecordingSampleRate mRate{};
    std::int64_t mLastInterval = -1;
    std::uint32_t mProgress = 0;
    bool mBound = false;
  };
} // namespace moho::perfpanel
