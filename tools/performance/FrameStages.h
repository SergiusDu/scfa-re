// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "JsonFields.h"
#include "Peaks.h"
#include "Recording.h"

namespace scfa::performance
{
  class FrameStages
  {
  public:
    void
    Observe(const JsonNode* trace, const Selection& selection, bool context, const PeakSample& sample, Peaks* peaks);
    void ObserveWindow(const JsonNode* trace, const Selection& selection, bool selected);
    [[nodiscard]] JsonNode Summary();
    [[nodiscard]] std::uint64_t EffectsWithoutQueue() const noexcept
    {
      return mWithoutQueue;
    }

  private:
    enum class QueueEvidence : std::uint8_t
    {
      SelectedWithoutQueue,
      Queued
    };

    struct QueueRecord
    {
      QueueEvidence evidence;
      std::uint64_t compositionNs = 0;
    };

    struct Distribution
    {
      std::vector<std::uint64_t> durations;
      std::uint64_t unavailable = 0;
      std::uint64_t startMissing = 0;
      std::uint64_t endMissing = 0;
      std::uint64_t reversed = 0;

      void Observe(std::uint64_t start, std::uint64_t end);
      [[nodiscard]] JsonNode Summary();
    };

    [[nodiscard]] std::uint64_t RecordFirstQueue(
      std::uint64_t event,
      const JsonNode& effect,
      const JsonNode& frame,
      std::uint64_t source,
      std::uint64_t queue
    );
    [[nodiscard]] JsonNode WindowSummary();

    template <std::size_t count>
    struct CheckpointRecord
    {
      std::uint64_t deliveredNs = 0;
      std::array<std::uint64_t, count> checkpoints{};
      std::uint16_t seen = 0;
    };

    std::unordered_map<std::uint64_t, QueueRecord> mQueueByEvent;
    std::unordered_map<std::uint64_t, CheckpointRecord<9>> mWheelByEvent;
    std::unordered_map<std::uint64_t, CheckpointRecord<5>> mDoubleClickByEvent;
    std::vector<std::uint64_t> mAcquiredEvents;
    std::vector<std::uint64_t> mRecordedFrameEvents;
    std::array<Distribution, 11> mHandlerStages;
    std::array<Distribution, 5> mStages;
    std::array<std::uint64_t, 6> mPresentCounts{};
    std::uint64_t mFirstQueued = 0;
    std::uint64_t mRepeatedQueued = 0;
    std::uint64_t mWithoutQueue = 0;
    std::uint64_t mMissingBatches = 0;
    std::uint64_t mCapacityUnavailable = 0;
    std::uint64_t mStorageUnavailable = 0;
    std::uint64_t mWindowCapacityUnavailable = 0;
    std::uint64_t mWindowStorageUnavailable = 0;
  };
} // namespace scfa::performance
