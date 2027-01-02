// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "core/FrameStages.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace scfa::performance
{
  namespace
  {
    constexpr std::array kStatuses = {
      std::string_view("queued"),
      std::string_view("occluded"),
      std::string_view("skipped"),
      std::string_view("rejected"),
      std::string_view("noImage"),
      std::string_view("unavailable")
    };
    constexpr std::array kStageNames =
      {"sourceToPoll", "pollToDelivery", "deliveryToComposition", "compositionToQueue", "sourceToQueue"};
    constexpr std::array<std::string_view, 11> kHandlerKinds{
      "unspecified",
      "keyDown",
      "keyUp",
      "pointerMotion",
      "pointerPress",
      "pointerRelease",
      "pointerBoundary",
      "wheel",
      "focusGain",
      "focusLoss",
      "text",
    };
    constexpr std::array<std::string_view, 9> kWheelCheckpoints{
      "wheelHandlerEntered",
      "wheelCursorReady",
      "wheelUiPassed",
      "wheelUiConsumed",
      "wheelViewLocked",
      "wheelZoomAttributed",
      "wheelZoomUnattributed",
      "wheelZoomApplied",
      "wheelZoomDiscarded",
    };
    constexpr std::array<std::string_view, 5> kDoubleClickCheckpoints{
      "doubleClickHandlerEntered",
      "doubleClickCursorReady",
      "doubleClickSelectionStarted",
      "doubleClickCandidatesReady",
      "doubleClickSelectionCommitted",
    };

    std::uint64_t LossCount(
      const JsonNode& trace,
      const std::string& field,
      const std::string_view label
    )
    {
      if (const auto* value = trace.Get(field)) {
        return Unsigned(*value, label);
      }
      return 0;
    }

    [[nodiscard]] std::uint64_t Time(
      const JsonNode& row,
      const std::string& field,
      const std::uint64_t event
    )
    {
      const auto* value = row.Get(field);
      return value == nullptr || value->kind == Kind::Null
        ? 0U
        : Unsigned(*value, field + " for event " + std::to_string(event));
    }
  } // namespace

  void FrameStages::Distribution::Observe(
    const std::uint64_t start,
    const std::uint64_t end
  )
  {
    if (start == 0 || end == 0) {
      ++unavailable;
      startMissing += start == 0;
      endMissing += end == 0;
    } else if (end < start) {
      ++unavailable;
      ++reversed;
    } else {
      durations.push_back(end - start);
    }
  }

  JsonNode FrameStages::Distribution::Summary()
  {
    std::ranges::sort(durations);
    const auto count = durations.size();
    const auto rank = [&](const std::size_t percentile) {
      if (count == 0) {
        return JsonNode{};
      }
      const auto rank = ((count - 1) / 100) * percentile + (((count - 1) % 100 + 1) * percentile - 1) / 100;
      return Integer(durations[rank]);
    };
    return online::JsonObject(
      {{"samples", Integer(count)},
       {"unavailable", Integer(unavailable)},
       {"startTimeMissing", Integer(startMissing)},
       {"endTimeMissing", Integer(endMissing)},
       {"reversedTimes", Integer(reversed)},
       {"p50Ns", rank(50)},
       {"p95Ns", rank(95)},
       {"p99Ns", rank(99)},
       {"maxNs", count == 0 ? JsonNode{} : Integer(durations.back())}}
    );
  }

  template <typename Record, typename Undo>
  void FrameStages::TouchRecord(
    Record& record,
    const bool inserted,
    const std::uint64_t event,
    std::vector<Undo>& undo
  )
  {
    if (!mBefore) {
      return;
    }
    if (inserted) {
      undo.push_back({event, std::nullopt});
      record.generation = mGeneration;
    } else if (record.generation != mGeneration) {
      undo.push_back({event, record});
      record.generation = mGeneration;
    }
  }

  void FrameStages::BeginRecord()
  {
    BeforeRecord before{};
    before.presentCounts = mPresentCounts;
    before.firstQueued = mFirstQueued;
    before.repeatedQueued = mRepeatedQueued;
    before.withoutQueue = mWithoutQueue;
    before.missingBatches = mMissingBatches;
    before.capacityUnavailable = mCapacityUnavailable;
    before.storageUnavailable = mStorageUnavailable;
    before.windowCapacityUnavailable = mWindowCapacityUnavailable;
    before.windowStorageUnavailable = mWindowStorageUnavailable;
    before.acquiredEvents = mAcquiredEvents.size();
    before.recordedFrameEvents = mRecordedFrameEvents.size();
    std::size_t index = 0;
    const auto snapshot = [&](const Distribution& distribution) {
      before.distributions[index++] = {
        distribution.durations.size(),
        distribution.unavailable,
        distribution.startMissing,
        distribution.endMissing,
        distribution.reversed
      };
    };
    for (const auto& distribution : mStages) {
      snapshot(distribution);
    }
    for (const auto& distribution : mHandlerStages) {
      snapshot(distribution);
    }
    mBefore = before;
    mQueueUndo.clear();
    mWheelUndo.clear();
    mDoubleClickUndo.clear();
    if (++mGeneration == 0) {
      for (auto& entry : mQueueByEvent) {
        entry.second.generation = 0;
      }
      for (auto& entry : mWheelByEvent) {
        entry.second.generation = 0;
      }
      for (auto& entry : mDoubleClickByEvent) {
        entry.second.generation = 0;
      }
      mGeneration = 1;
    }
  }

  void FrameStages::CommitRecord()
  {
    mBefore.reset();
    mQueueUndo.clear();
    mWheelUndo.clear();
    mDoubleClickUndo.clear();
  }

  void FrameStages::RollbackRecord()
  {
    if (mBefore) {
      const auto before = std::move(*mBefore);
      mPresentCounts = before.presentCounts;
      mFirstQueued = before.firstQueued;
      mRepeatedQueued = before.repeatedQueued;
      mWithoutQueue = before.withoutQueue;
      mMissingBatches = before.missingBatches;
      mCapacityUnavailable = before.capacityUnavailable;
      mStorageUnavailable = before.storageUnavailable;
      mWindowCapacityUnavailable = before.windowCapacityUnavailable;
      mWindowStorageUnavailable = before.windowStorageUnavailable;
      mAcquiredEvents.resize(before.acquiredEvents);
      mRecordedFrameEvents.resize(before.recordedFrameEvents);
      std::size_t index = 0;
      const auto restore = [&](Distribution& distribution) {
        const auto& saved = before.distributions[index++];
        distribution.durations.resize(saved.durations);
        distribution.unavailable = saved.unavailable;
        distribution.startMissing = saved.startMissing;
        distribution.endMissing = saved.endMissing;
        distribution.reversed = saved.reversed;
      };
      for (auto& distribution : mStages) {
        restore(distribution);
      }
      for (auto& distribution : mHandlerStages) {
        restore(distribution);
      }
      const auto restoreRecords = [](auto& records, const auto& undo) {
        for (const auto& [event, saved] : undo) {
          const auto entry = records.find(event);
          if (entry == records.end()) {
            if (saved) {
              records.emplace(event, *saved);
            }
          } else if (saved) {
            entry->second = *saved;
          } else {
            records.erase(entry);
          }
        }
      };
      restoreRecords(mQueueByEvent, mQueueUndo);
      restoreRecords(mWheelByEvent, mWheelUndo);
      restoreRecords(mDoubleClickByEvent, mDoubleClickUndo);
    }
    CommitRecord();
  }

  void FrameStages::Observe(
    const JsonNode* trace,
    const Selection& selection,
    const bool context,
    const PeakSample& sample,
    Peaks* const peaks
  )
  {
    if (trace == nullptr || trace->kind == Kind::Null) {
      mMissingBatches += context;
      return;
    }
    const auto& frames = Require(
      trace->kind == Kind::Object ? trace->Get("frames") : nullptr,
      Kind::Array,
      "input frame trace needs a frames array"
    );
    if (context) {
      mCapacityUnavailable += LossCount(*trace, "capacityUnavailable", "frame trace capacity loss");
      mStorageUnavailable += LossCount(*trace, "storageUnavailable", "frame trace storage loss");
    }
    for (std::size_t frameIndex = 0; frameIndex < frames.items.size(); ++frameIndex) {
      const auto& frame = frames.items[frameIndex];
      const auto& effects = Require(
        frame.kind == Kind::Object ? frame.Get("effects") : nullptr, Kind::Array, "input frame needs an effects array"
      );
      const auto tick = Tick(frame.Get("renderTick"), "frame renderTick");
      const auto* status = frame.Get("status");
      const auto result = status != nullptr && status->kind == Kind::String ? std::ranges::find(kStatuses, status->text)
                                                                            : kStatuses.end();
      if (result == kStatuses.end()) {
        throw std::runtime_error("invalid present result for renderTick " + (tick ? std::to_string(*tick) : "null"));
      }

      bool selected = context && selection.IncludesTick(tick);
      std::optional<std::uint64_t> segment;
      if (selected && (selection.segment || peaks != nullptr) && sample.segment) {
        const auto* epoch = frame.Get("replaySeekEpoch");
        if (epoch != nullptr && epoch->kind != Kind::Null) {
          const auto number = Unsigned(*epoch, "frame replay seek epoch");
          if (number != UINT64_MAX) {
            segment = number + 1;
          }
        }
      }
      selected &= !selection.segment || selection.segment == segment;

      bool matched = false;
      for (const auto& effect : effects.items) {
        const auto event = EventId(effect);
        if (event == 0) {
          throw std::runtime_error("input frame effect has no event ID");
        }
        if (selection.inputId && event != *selection.inputId) {
          continue;
        }
        if (selection.frameStages) {
          mRecordedFrameEvents.push_back(event);
        }
        matched |= selected;
        if (result == kStatuses.begin()) {
          auto [evidence, inserted] = mQueueByEvent.try_emplace(event, QueueRecord{QueueEvidence::Queued});
          TouchRecord(evidence->second, inserted, event, mQueueUndo);
          const bool pending = evidence->second.evidence == QueueEvidence::SelectedWithoutQueue;
          if (pending) {
            evidence->second.evidence = QueueEvidence::Queued;
            --mWithoutQueue;
          }
          if (selected) {
            if (inserted || pending) {
              const auto source = Time(effect, "sourceNs", event);
              const auto queue = Time(frame, "queuedNs", event);
              if (selection.frameStages) {
                evidence->second.compositionNs = RecordFirstQueue(event, effect, frame, source, queue);
              }
              if (peaks != nullptr) {
                const auto* const witnesses = effect.Get("witnesses");
                if (witnesses != nullptr) {
                  (void)Require(witnesses, Kind::Array, "frame witnesses must be an array");
                }
                peaks->ObserveInput(
                  sample,
                  {
                    .index = frameIndex,
                    .renderTick = tick,
                    .segment = segment,
                    .event = event,
                    .source = source,
                    .poll = Time(effect, "pollNs", event),
                    .delivery = Time(effect, "deliveredNs", event),
                    .drawStart = Time(frame, "drawStartedNs", event),
                    .composed = Time(frame, "composedNs", event),
                    .queued = queue,
                    .witnesses = witnesses,
                  }
                );
              }
            } else {
              ++mRepeatedQueued;
            }
          }
        } else if (selected) {
          auto [evidence, inserted] =
            mQueueByEvent.try_emplace(event, QueueRecord{QueueEvidence::SelectedWithoutQueue});
          TouchRecord(evidence->second, inserted, event, mQueueUndo);
          mWithoutQueue += inserted;
        }
      }
      mPresentCounts[static_cast<std::size_t>(result - kStatuses.begin())] += matched;
    }
  }

  std::uint64_t FrameStages::RecordFirstQueue(
    const std::uint64_t event,
    const JsonNode& effect,
    const JsonNode& frame,
    const std::uint64_t source,
    const std::uint64_t queue
  )
  {
    const auto poll = Time(effect, "pollNs", event);
    const auto delivery = Time(effect, "deliveredNs", event);
    const auto composition = Time(frame, "composedNs", event);
    mStages[0].Observe(source, poll);
    mStages[1].Observe(poll, delivery);
    mStages[2].Observe(delivery, composition);
    mStages[3].Observe(composition, queue);
    mStages[4].Observe(source, queue);
    ++mFirstQueued;
    return composition;
  }

  void FrameStages::ObserveWindow(
    const JsonNode* const trace,
    const Selection& selection,
    const bool selected
  )
  {
    if (!selected || trace == nullptr || trace->kind == Kind::Null) {
      return;
    }
    const auto& receipts = Require(
      trace->kind == Kind::Object ? trace->Get("receipts") : nullptr, Kind::Array, "input window trace needs receipts"
    );
    mWindowCapacityUnavailable += LossCount(*trace, "capacityUnavailable", "window trace capacity loss");
    mWindowStorageUnavailable += LossCount(*trace, "storageUnavailable", "window trace storage loss");
    for (const auto& row : receipts.items) {
      const auto stage = row.String("stage");
      const bool acquired = stage == "acquired";
      const auto wheelStep = std::ranges::find(kWheelCheckpoints, stage);
      const auto doubleClickStep = std::ranges::find(kDoubleClickCheckpoints, stage);
      const bool handler = stage == "shellHandlerAccepted" || stage == "shellHandlerDeclined";
      if (
        !acquired && !handler && wheelStep == kWheelCheckpoints.end() &&
        doubleClickStep == kDoubleClickCheckpoints.end()
      ) {
        continue;
      }
      const auto id = EventId(row);
      if (id == 0) {
        throw std::runtime_error("input checkpoint has no event ID");
      }
      if (selection.inputId && id != *selection.inputId) {
        continue;
      }
      if (acquired) {
        mAcquiredEvents.push_back(id);
        continue;
      }
      const auto delivery = OptionalUnsigned(row.Get("deliveredNs"), "checkpoint delivery time").value_or(0);
      const auto time = OptionalUnsigned(row.Get("checkpointNs"), "checkpoint time").value_or(0);
      const auto record = [&](auto& series, const std::size_t index) {
        if ((series.seen & (1U << index)) != 0) {
          throw std::runtime_error("duplicate " + stage + " for input " + std::to_string(id));
        }
        if (series.seen != 0 && series.deliveredNs != delivery) {
          throw std::runtime_error("different delivery time at " + stage + " for input " + std::to_string(id));
        }
        series.seen |= static_cast<std::uint16_t>(1U << index);
        series.checkpoints[index] = time;
        series.deliveredNs = delivery;
      };
      if (handler) {
        const auto kind = std::ranges::find(kHandlerKinds, row.String("eventKind"));
        const auto index = kind == kHandlerKinds.end() ? 0U : static_cast<std::size_t>(kind - kHandlerKinds.begin());
        mHandlerStages[index].Observe(delivery, time);
      } else if (wheelStep != kWheelCheckpoints.end()) {
        auto [series, inserted] = mWheelByEvent.try_emplace(id, CheckpointRecord<9>{});
        TouchRecord(series->second, inserted, id, mWheelUndo);
        record(series->second, static_cast<std::size_t>(wheelStep - kWheelCheckpoints.begin()));
      } else {
        auto [series, inserted] = mDoubleClickByEvent.try_emplace(id, CheckpointRecord<5>{});
        TouchRecord(series->second, inserted, id, mDoubleClickUndo);
        record(series->second, static_cast<std::size_t>(doubleClickStep - kDoubleClickCheckpoints.begin()));
      }
    }
  }

  JsonNode FrameStages::WindowSummary()
  {
    std::vector<std::pair<std::string, JsonNode>> handlers;
    for (std::size_t index = 0; index < kHandlerKinds.size(); ++index) {
      auto& duration = mHandlerStages[index];
      if (!duration.durations.empty() || duration.unavailable != 0) {
        handlers.emplace_back(kHandlerKinds[index], duration.Summary());
      }
    }

    Distribution handlerEntry;
    Distribution cursor;
    Distribution ui;
    Distribution camera;
    Distribution application;
    Distribution composition;
    Distribution appliedToComposition;
    std::uint64_t uiConsumed = 0;
    std::uint64_t viewLocked = 0;
    std::uint64_t zoomUnattributed = 0;
    std::uint64_t zoomDiscarded = 0;
    for (const auto& [id, wheel] : mWheelByEvent) {
      const auto& [entry, ready, passed, consumed, locked, attributed, unattributed, applied, discarded] =
        wheel.checkpoints;
      const auto seen = [&](const std::size_t step) noexcept {
        return (wheel.seen & (1U << step)) != 0;
      };
      handlerEntry.Observe(wheel.deliveredNs, entry);
      cursor.Observe(entry, ready);
      ui.Observe(ready, seen(2) ? passed : seen(3) ? consumed : locked);
      uiConsumed += seen(3);
      viewLocked += seen(4);
      zoomUnattributed += seen(6);
      zoomDiscarded += seen(8);
      if (seen(2)) {
        camera.Observe(passed, seen(5) ? attributed : unattributed);
      }
      if (seen(5)) {
        const auto queue = mQueueByEvent.find(id);
        const auto composed = queue != mQueueByEvent.end() ? queue->second.compositionNs : 0;
        application.Observe(attributed, applied);
        composition.Observe(attributed, composed);
        if (seen(7)) {
          appliedToComposition.Observe(applied, composed);
        }
      }
    }
    Distribution doubleClickEntry;
    Distribution doubleClickCursor;
    Distribution doubleClickDecision;
    Distribution doubleClickCandidates;
    Distribution doubleClickCommit;
    std::uint64_t noSelectionStart = 0;
    for (const auto& item : mDoubleClickByEvent) {
      const auto& doubleClick = item.second;
      const auto& [entry, ready, started, candidates, committed] = doubleClick.checkpoints;
      doubleClickEntry.Observe(doubleClick.deliveredNs, entry);
      doubleClickCursor.Observe(entry, ready);
      if ((doubleClick.seen & (1U << 2)) != 0) {
        doubleClickDecision.Observe(ready, started);
        doubleClickCandidates.Observe(started, candidates);
        doubleClickCommit.Observe(candidates, committed);
      } else {
        ++noSelectionStart;
      }
    }
    return online::JsonObject({
      {"deliveryToHandlerReturn", online::JsonObject(std::move(handlers))},
      {"doubleClick",
       online::JsonObject({
         {"deliveryToHandlerEntry", doubleClickEntry.Summary()},
         {"handlerEntryToCursorReady", doubleClickCursor.Summary()},
         {"cursorReadyToSelectionStart", doubleClickDecision.Summary()},
         {"selectionStartToCandidatesReady", doubleClickCandidates.Summary()},
         {"candidatesReadyToSelectionCommit", doubleClickCommit.Summary()},
         {"noSelectionStart", Integer(noSelectionStart)},
       })},
      {"wheel",
       online::JsonObject({
         {"deliveryToHandlerEntry", handlerEntry.Summary()},
         {"handlerEntryToCursorReady", cursor.Summary()},
         {"cursorReadyToUiDecision", ui.Summary()},
         {"uiPassedToZoomDecision", camera.Summary()},
         {"zoomAttributedToApplication", application.Summary()},
         {"zoomAttributedToComposition", composition.Summary()},
         {"zoomAppliedToComposition", appliedToComposition.Summary()},
         {"uiConsumed", Integer(uiConsumed)},
         {"viewLocked", Integer(viewLocked)},
         {"zoomUnattributed", Integer(zoomUnattributed)},
         {"zoomDiscarded", Integer(zoomDiscarded)},
       })},
    });
  }

  JsonNode FrameStages::Summary()
  {
    std::ranges::sort(mAcquiredEvents);
    const auto duplicates = std::ranges::unique(mAcquiredEvents);
    mAcquiredEvents.erase(duplicates.begin(), duplicates.end());
    std::ranges::sort(mRecordedFrameEvents);
    const auto withoutFrame = std::ranges::count_if(mAcquiredEvents, [this](const std::uint64_t id) {
      return !std::ranges::binary_search(mRecordedFrameEvents, id);
    });
    std::vector<std::pair<std::string, JsonNode>> results;
    for (std::size_t at = 0; at < kStatuses.size(); ++at) {
      if (mPresentCounts[at] != 0) {
        results.emplace_back(kStatuses[at], Integer(mPresentCounts[at]));
      }
    }
    std::vector<std::pair<std::string, JsonNode>> stages;
    stages.reserve(kStageNames.size());
    for (std::size_t at = 0; at < kStageNames.size(); ++at) {
      stages.emplace_back(kStageNames[at], mStages[at].Summary());
    }
    return online::JsonObject({
      {"acquiredEvents", Integer(mAcquiredEvents.size())},
      {"acquiredWithoutRecordedFrame", Integer(static_cast<std::uint64_t>(withoutFrame))},
      {"firstQueuedEvents", Integer(mFirstQueued)},
      {"repeatedQueuedEffects", Integer(mRepeatedQueued)},
      {"eventsWithoutRecordedQueue", Integer(mWithoutQueue)},
      {"presentResults", online::JsonObject(std::move(results))},
      {"missingTraceBatches", Integer(mMissingBatches)},
      {"capacityUnavailable", Integer(mCapacityUnavailable)},
      {"storageUnavailable", Integer(mStorageUnavailable)},
      {"windowCapacityUnavailable", Integer(mWindowCapacityUnavailable)},
      {"windowStorageUnavailable", Integer(mWindowStorageUnavailable)},
      {"stages", online::JsonObject(std::move(stages))},
      {"windowStages", WindowSummary()},
    });
  }
} // namespace scfa::performance
