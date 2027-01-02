// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <unordered_map>
#include <vector>

#include "core/JsonFields.h"
#include "core/Peaks.h"
#include "core/Selection.h"

namespace scfa::performance
{
  class FrameStages
  {
  public:
    FrameStages() = default;
    FrameStages(const FrameStages&) = delete;
    FrameStages& operator=(const FrameStages&) = delete;
    FrameStages(FrameStages&&) = delete;
    FrameStages& operator=(FrameStages&&) = delete;

    /** Start one record's observations; its facts are journaled until CommitRecord or RollbackRecord. */
    void BeginRecord();
    void CommitRecord();
    void RollbackRecord();
    void
    Observe(const JsonNode* trace, const Selection& selection, bool context, const PeakSample& sample, Peaks* peaks);
    void ObserveWindow(const JsonNode* trace, const Selection& selection, bool selected);
    [[nodiscard]] JsonNode Summary();
    [[nodiscard]] std::uint64_t EffectsWithoutQueue() const noexcept
    {
      return mWithoutQueue;
    }

  private:
    static constexpr std::size_t kHandlerStageCount = 11;
    static constexpr std::size_t kStageCount = 5;
    static constexpr std::size_t kPresentCount = 6;

    enum class QueueEvidence : std::uint8_t
    {
      SelectedWithoutQueue,
      Queued
    };

    struct QueueRecord
    {
      QueueEvidence evidence;
      std::uint64_t compositionNs = 0;
      std::uint64_t generation = 0;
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
      std::uint64_t generation = 0;
    };

    struct DistributionBefore
    {
      std::size_t durations = 0;
      std::uint64_t unavailable = 0;
      std::uint64_t startMissing = 0;
      std::uint64_t endMissing = 0;
      std::uint64_t reversed = 0;
    };

    struct BeforeRecord
    {
      std::array<DistributionBefore, kHandlerStageCount + kStageCount> distributions{};
      std::array<std::uint64_t, kPresentCount> presentCounts{};
      std::uint64_t firstQueued = 0;
      std::uint64_t repeatedQueued = 0;
      std::uint64_t withoutQueue = 0;
      std::uint64_t missingBatches = 0;
      std::uint64_t capacityUnavailable = 0;
      std::uint64_t storageUnavailable = 0;
      std::uint64_t windowCapacityUnavailable = 0;
      std::uint64_t windowStorageUnavailable = 0;
      std::size_t acquiredEvents = 0;
      std::size_t recordedFrameEvents = 0;
    };

    struct QueueUndo
    {
      std::uint64_t event;
      std::optional<QueueRecord> before;
    };

    struct WheelUndo
    {
      std::uint64_t event;
      std::optional<CheckpointRecord<9>> before;
    };

    struct DoubleClickUndo
    {
      std::uint64_t event;
      std::optional<CheckpointRecord<5>> before;
    };

    template <typename Record, typename Undo>
    void TouchRecord(Record& record, bool inserted, std::uint64_t event, std::vector<Undo>& undo);

    std::unordered_map<std::uint64_t, QueueRecord> mQueueByEvent;
    std::unordered_map<std::uint64_t, CheckpointRecord<9>> mWheelByEvent;
    std::unordered_map<std::uint64_t, CheckpointRecord<5>> mDoubleClickByEvent;
    std::vector<std::uint64_t> mAcquiredEvents;
    std::vector<std::uint64_t> mRecordedFrameEvents;
    std::array<Distribution, kHandlerStageCount> mHandlerStages;
    std::array<Distribution, kStageCount> mStages;
    std::array<std::uint64_t, kPresentCount> mPresentCounts{};
    std::uint64_t mFirstQueued = 0;
    std::uint64_t mRepeatedQueued = 0;
    std::uint64_t mWithoutQueue = 0;
    std::uint64_t mMissingBatches = 0;
    std::uint64_t mCapacityUnavailable = 0;
    std::uint64_t mStorageUnavailable = 0;
    std::uint64_t mWindowCapacityUnavailable = 0;
    std::uint64_t mWindowStorageUnavailable = 0;
    std::optional<BeforeRecord> mBefore;
    std::vector<QueueUndo> mQueueUndo;
    std::vector<WheelUndo> mWheelUndo;
    std::vector<DoubleClickUndo> mDoubleClickUndo;
    std::uint64_t mGeneration = 0;
  };
} // namespace scfa::performance
