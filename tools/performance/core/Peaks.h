// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <unordered_map>
#include <variant>
#include <vector>

#include "core/JsonFields.h"
#include "core/PeakMetricCatalog.h"

namespace scfa::performance
{
  struct CameraWindow;

  struct PeakSample
  {
    std::uint64_t sequence;
    std::optional<std::int64_t> gameTick;
    std::optional<std::uint64_t> session;
    std::optional<std::uint64_t> segment;
    const JsonNode* replay;
    const CameraWindow* camera = nullptr;
  };

  struct PeakInputFrame
  {
    std::uint64_t index;
    std::optional<std::int64_t> renderTick;
    std::optional<std::uint64_t> segment;
    std::uint64_t event;
    std::uint64_t source;
    std::uint64_t poll;
    std::uint64_t delivery;
    std::uint64_t drawStart;
    std::uint64_t composed;
    std::uint64_t queued;
    const JsonNode* witnesses;
  };

  class Peaks
  {
  public:
    explicit Peaks(std::uint64_t count, std::uint64_t cameraBinUnits = 0);
    Peaks(const Peaks&) = delete;
    Peaks& operator=(const Peaks&) = delete;
    Peaks(Peaks&&) = delete;
    Peaks& operator=(Peaks&&) = delete;

    /** Start one record's observations; its facts are journaled until CommitRecord or RollbackRecord. */
    void BeginRecord();
    void CommitRecord();
    void RollbackRecord();
    void ObserveSample(const JsonNode& metrics, const PeakSample& sample);
    void ObserveInput(const PeakSample& sample, const PeakInputFrame& frame);
    [[nodiscard]] JsonNode Summary(std::uint64_t effectsWithoutQueue) const;

  private:
    using Value = std::variant<double, std::uint64_t>;

    struct Entry
    {
      Value value;
      JsonNode row;
    };

    struct Metric
    {
      std::uint64_t readings = 0;
      std::uint64_t unavailable = 0;
      std::uint64_t reversed = 0;
      std::uint64_t missingSource = 0;
      std::uint64_t missingQueue = 0;
      std::vector<Entry> entries;
    };

    struct MetricScalars
    {
      std::uint64_t readings = 0;
      std::uint64_t unavailable = 0;
      std::uint64_t reversed = 0;
      std::uint64_t missingSource = 0;
      std::uint64_t missingQueue = 0;
    };

    static constexpr std::size_t kInputMetric = kPeakMetrics.size();
    static constexpr std::size_t kTickMetric = kPeakMetrics.size() + 1;
    static constexpr std::size_t kMetricCount = kPeakMetrics.size() + 2;

    struct BeforeRecord
    {
      std::array<MetricScalars, kMetricCount> metrics{};
      std::uint64_t cameraMissing = 0;
      std::uint64_t cameraMixed = 0;
      std::uint64_t cameraUnbinned = 0;
    };

    [[nodiscard]] Metric& MetricAt(std::size_t index);
    void TouchEntries(Metric& metric, std::size_t metricIndex);

    void Record(
      Metric& metric,
      std::size_t metricIndex,
      Value value,
      const PeakSample& sample,
      const PeakInputFrame* frame,
      const JsonNode* historical = nullptr,
      PeakOrder order = PeakOrder::High
    );
    void ObserveCameraBin(const JsonNode& metrics, const PeakSample& sample);
    [[nodiscard]] JsonNode CameraBins() const;

    struct CameraBin
    {
      std::uint64_t readings = 0;
      double meanGpuMs = 0.0;
      double maxGpuMs = 0.0;
      std::uint64_t maxSequence = 0;
      std::optional<std::int64_t> maxTick;
    };

    std::size_t mCount;
    std::array<Metric, kPeakMetrics.size()> mSamples;
    Metric mInput;
    Metric mTickHistory;
    std::uint64_t mCameraBinUnits;
    std::map<std::uint64_t, CameraBin> mCameraBins;
    std::uint64_t mCameraMissing = 0;
    std::uint64_t mCameraMixed = 0;
    std::uint64_t mCameraUnbinned = 0;
    std::optional<BeforeRecord> mBefore;
    std::array<std::optional<std::vector<Entry>>, kMetricCount> mEntriesUndo;
    std::unordered_map<std::uint64_t, std::optional<CameraBin>> mBinUndo;
  };
} // namespace scfa::performance
