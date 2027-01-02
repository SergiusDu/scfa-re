// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "core/Peaks.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

#include "core/CameraTimeline.h"
#include "core/Selection.h"

namespace scfa::performance
{
  namespace
  {
    [[nodiscard]] JsonNode OptionalInteger(
      const auto number
    )
    {
      return number ? online::JsonDigits(std::to_string(*number)) : JsonNode{};
    }

    [[nodiscard]] std::optional<double> MetricValue(
      const JsonNode& object,
      const char* field
    )
    {
      const auto* value = object.Get(field);
      if (value == nullptr || value->kind == Kind::Null) {
        return std::nullopt;
      }
      if (value->kind != Kind::Number || !std::isfinite(value->number) || value->number < 0.0) {
        throw std::runtime_error(std::string("invalid numeric metric ") + field);
      }
      return value->number;
    }

    [[nodiscard]] const JsonNode* SampleValue(
      const JsonNode& sample,
      const PeakMetric& metric
    )
    {
      const auto* node = &sample;
      for (const auto* field : metric.path) {
        if (field == nullptr || node == nullptr || node->kind == Kind::Null) {
          break;
        }
        node = Require(node, Kind::Object, "metric path needs an object").Get(field);
      }
      return node != nullptr && node->kind != Kind::Null ? node : nullptr;
    }

    [[nodiscard]] JsonNode Duration(
      const std::uint64_t start,
      const std::uint64_t end
    )
    {
      return start != 0 && end >= start ? Integer(end - start) : JsonNode{};
    }
  } // namespace

  Peaks::Peaks(
    const std::uint64_t count,
    const std::uint64_t cameraBinUnits
  )
    : mCount(static_cast<std::size_t>(count))
    , mCameraBinUnits(cameraBinUnits)
  {
    if (count == 0 || count > kMaxPeaksPerMetric) {
      throw std::invalid_argument("peak count must be between 1 and 10");
    }
  }

  Peaks::Metric& Peaks::MetricAt(
    const std::size_t index
  )
  {
    if (index < kPeakMetrics.size()) {
      return mSamples[index];
    }
    return index == kInputMetric ? mInput : mTickHistory;
  }

  void Peaks::TouchEntries(
    Metric& metric,
    const std::size_t metricIndex
  )
  {
    if (mBefore && !mEntriesUndo[metricIndex]) {
      mEntriesUndo[metricIndex] = metric.entries;
    }
  }

  void Peaks::BeginRecord()
  {
    BeforeRecord before{};
    for (std::size_t index = 0; index < kMetricCount; ++index) {
      const auto& metric = MetricAt(index);
      before.metrics[index] = {
        metric.readings, metric.unavailable, metric.reversed, metric.missingSource, metric.missingQueue
      };
    }
    before.cameraMissing = mCameraMissing;
    before.cameraMixed = mCameraMixed;
    before.cameraUnbinned = mCameraUnbinned;
    mBefore = before;
    for (auto& undo : mEntriesUndo) {
      undo.reset();
    }
    mBinUndo.clear();
  }

  void Peaks::CommitRecord()
  {
    mBefore.reset();
    for (auto& undo : mEntriesUndo) {
      undo.reset();
    }
    mBinUndo.clear();
  }

  void Peaks::RollbackRecord()
  {
    if (mBefore) {
      const auto before = std::move(*mBefore);
      for (std::size_t index = 0; index < kMetricCount; ++index) {
        auto& metric = MetricAt(index);
        const auto& saved = before.metrics[index];
        metric.readings = saved.readings;
        metric.unavailable = saved.unavailable;
        metric.reversed = saved.reversed;
        metric.missingSource = saved.missingSource;
        metric.missingQueue = saved.missingQueue;
        if (mEntriesUndo[index]) {
          metric.entries = std::move(*mEntriesUndo[index]);
        }
      }
      mCameraMissing = before.cameraMissing;
      mCameraMixed = before.cameraMixed;
      mCameraUnbinned = before.cameraUnbinned;
      for (const auto& [key, saved] : mBinUndo) {
        const auto bin = mCameraBins.find(key);
        if (bin == mCameraBins.end()) {
          if (saved) {
            mCameraBins.emplace(key, *saved);
          }
        } else if (saved) {
          bin->second = *saved;
        } else {
          mCameraBins.erase(bin);
        }
      }
    }
    CommitRecord();
  }

  void Peaks::ObserveSample(
    const JsonNode& metrics,
    const PeakSample& sample
  )
  {
    if (mCameraBinUnits != 0) {
      ObserveCameraBin(metrics, sample);
    }
    for (std::size_t i = 0; i < kPeakMetrics.size(); ++i) {
      auto& metric = mSamples[i];
      const auto& entry = kPeakMetrics[i];
      const auto* value = SampleValue(metrics, entry);
      if (value == nullptr) {
        ++metric.unavailable;
        continue;
      }
      if (std::string_view(entry.unit) == "bytes") {
        Record(metric, i, Unsigned(*value, entry.stage), sample, nullptr, nullptr, entry.order);
        continue;
      }
      if (value->kind != Kind::Number || !std::isfinite(value->number) || (!entry.signedValue && value->number < 0)) {
        throw std::runtime_error(std::string("invalid numeric metric ") + entry.stage);
      }
      Record(metric, i, value->number, sample, nullptr, nullptr, entry.order);
    }
    const auto* scene = metrics.Get("scene");
    const auto* ticks = scene != nullptr ? scene->Get("ticks") : nullptr;
    const JsonNode* longest = nullptr;
    double longestMs = 0.0;
    if (ticks != nullptr && ticks->kind != Kind::Null) {
      for (const auto& tick : Require(ticks, Kind::Array, "simulation ticks need an array").items) {
        const auto duration = MetricValue(Require(&tick, Kind::Object, "simulation tick needs an object"), "tickMs");
        if (duration && (longest == nullptr || *duration > longestMs)) {
          longest = &tick;
          longestMs = *duration;
        }
      }
    }
    if (longest == nullptr) {
      ++mTickHistory.unavailable;
    } else {
      Record(mTickHistory, kTickMetric, longestMs, sample, nullptr, longest);
    }
  }

  void Peaks::ObserveCameraBin(
    const JsonNode& metrics,
    const PeakSample& sample
  )
  {
    const auto gpu = MetricValue(metrics, "gpuMs");
    const auto* camera = sample.camera;
    if (!gpu || camera == nullptr || camera->incomplete || !camera->nearDistance || !camera->farDistance) {
      ++mCameraMissing;
      return;
    }
    const double width = static_cast<double>(mCameraBinUnits);
    const double near = std::floor(*camera->nearDistance / width);
    const double far = std::floor(*camera->farDistance / width);
    if (camera->mixedView || near != far) {
      ++mCameraMixed;
      return;
    }
    if (near >= static_cast<double>(std::numeric_limits<std::uint64_t>::max())) {
      ++mCameraUnbinned;
      return;
    }
    const auto key = static_cast<std::uint64_t>(near);
    auto bin = mCameraBins.find(key);
    if (bin == mCameraBins.end()) {
      if (mCameraBins.size() == 64u) {
        ++mCameraUnbinned;
        return;
      }
      if (mBefore && !mBinUndo.contains(key)) {
        mBinUndo.emplace(key, std::nullopt);
      }
      bin = mCameraBins.try_emplace(key).first;
    } else if (mBefore && !mBinUndo.contains(key)) {
      mBinUndo.emplace(key, bin->second);
    }
    auto& values = bin->second;
    if (values.readings == 0 || *gpu > values.maxGpuMs) {
      values.maxGpuMs = *gpu;
      values.maxSequence = sample.sequence;
      values.maxTick = sample.gameTick;
    }
    ++values.readings;
    values.meanGpuMs += (*gpu - values.meanGpuMs) / static_cast<double>(values.readings);
  }

  JsonNode Peaks::CameraBins() const
  {
    std::vector<JsonNode> rows;
    rows.reserve(mCameraBins.size());
    for (const auto& [index, bin] : mCameraBins) {
      const double begin = static_cast<double>(index) * static_cast<double>(mCameraBinUnits);
      rows.push_back(
        online::JsonObject({
          {"fromDistance", online::JsonNumber(begin)},
          {"toDistanceExclusive", online::JsonNumber(begin + static_cast<double>(mCameraBinUnits))},
          {"windows", Integer(bin.readings)},
          {"meanWindowGpuMs", online::JsonNumber(bin.meanGpuMs)},
          {"maxWindowGpuMs", online::JsonNumber(bin.maxGpuMs)},
          {"maxSequence", Integer(bin.maxSequence)},
          {"maxGameTick", OptionalInteger(bin.maxTick)},
        })
      );
    }
    return online::JsonObject({
      {"binUnits", Integer(mCameraBinUnits)},
      {"cameraScope", online::JsonString("drawsSincePreviousSample")},
      {"gpuScope", online::JsonString("meanOfGpuQueriesAvailableToTheReading")},
      {"unavailableWindows", Integer(mCameraMissing)},
      {"mixedWindows", Integer(mCameraMixed)},
      {"unbinnedWindows", Integer(mCameraUnbinned)},
      {"bins", online::JsonArray(std::move(rows))},
    });
  }

  void Peaks::ObserveInput(
    const PeakSample& sample,
    const PeakInputFrame& frame
  )
  {
    if (frame.source == 0 || frame.queued == 0 || frame.queued < frame.source) {
      ++mInput.unavailable;
      mInput.reversed += frame.source != 0 && frame.queued != 0 && frame.queued < frame.source;
      mInput.missingSource += frame.source == 0;
      mInput.missingQueue += frame.queued == 0;
      return;
    }
    Record(mInput, kInputMetric, frame.queued - frame.source, sample, &frame);
  }

  void Peaks::Record(
    Metric& metric,
    const std::size_t metricIndex,
    const Value value,
    const PeakSample& sample,
    const PeakInputFrame* const frame,
    const JsonNode* const historical,
    const PeakOrder order
  )
  {
    ++metric.readings;
    auto& entries = metric.entries;
    const auto place = std::ranges::find_if(entries, [value, order](const Entry& entry) {
      return order == PeakOrder::High ? value > entry.value : value < entry.value;
    });
    if (place == entries.end() && entries.size() == mCount) {
      return;
    }
    const auto tick = frame != nullptr ? frame->renderTick : historical != nullptr ? std::nullopt : sample.gameTick;
    const auto gameSegment = frame != nullptr ? frame->segment : sample.segment;
    const JsonNode number = std::holds_alternative<double>(value) ? online::JsonNumber(std::get<double>(value))
                                                                  : Integer(std::get<std::uint64_t>(value));
    auto row = online::JsonObject({
      {"value", number},
      {"sequence", Integer(sample.sequence)},
      {"session", OptionalInteger(sample.session)},
      {"gameTick", OptionalInteger(tick)},
      {"tickSource",
       historical != nullptr ? JsonNode{} : online::JsonString(frame != nullptr ? "renderTick" : "sample")},
      {"replaySegment", OptionalInteger(gameSegment)},
      {"replay", sample.replay != nullptr ? *sample.replay : JsonNode{}},
    });
    if (frame != nullptr) {
      row.members.emplace_back("frameIndex", Integer(frame->index));
      row.members.emplace_back("eventId", online::JsonString(std::to_string(frame->event)));
      row.members.emplace_back("witnesses", frame->witnesses != nullptr ? *frame->witnesses : JsonNode{});
      row.members.emplace_back(
        "stageNs",
        online::JsonObject({
          {"sourceToPoll", Duration(frame->source, frame->poll)},
          {"pollToDelivery", Duration(frame->poll, frame->delivery)},
          {"deliveryToDrawStart", Duration(frame->delivery, frame->drawStart)},
          {"drawStartToComposition", Duration(frame->drawStart, frame->composed)},
          {"deliveryToComposition", Duration(frame->delivery, frame->composed)},
          {"compositionToQueue", Duration(frame->composed, frame->queued)},
        })
      );
      if (frame->drawStart != 0 && frame->delivery != 0) {
        row.members.emplace_back("deliveryAfterDrawStart", online::JsonBool(frame->delivery > frame->drawStart));
      }
    }
    if (historical != nullptr) {
      const auto age = MetricValue(*historical, "ageSeconds");
      row.members.emplace_back("ageSeconds", age ? online::JsonNumber(*age) : JsonNode{});
      row.members.emplace_back("sampleGameTick", OptionalInteger(sample.gameTick));
    }
    if (frame == nullptr && sample.camera != nullptr) {
      const auto& camera = *sample.camera;
      if (camera.firstRevision != 0 || camera.incomplete) {
        auto focus = JsonNode{};
        if (camera.lastFocus) {
          focus = online::JsonArray({
            online::JsonNumber((*camera.lastFocus)[0]),
            online::JsonNumber((*camera.lastFocus)[1]),
            online::JsonNumber((*camera.lastFocus)[2]),
          });
        }
        row.members.emplace_back(
          "cameraWindow",
          online::JsonObject({
            {"firstRevision", Integer(camera.firstRevision)},
            {"lastRevision", Integer(camera.lastRevision)},
            {"nearDistance", camera.nearDistance ? online::JsonNumber(*camera.nearDistance) : JsonNode{}},
            {"farDistance", camera.farDistance ? online::JsonNumber(*camera.farDistance) : JsonNode{}},
            {"lastFocus", std::move(focus)},
            {"focusChanged", online::JsonBool(camera.focusChanged)},
            {"mixedView", online::JsonBool(camera.mixedView)},
            {"incomplete", online::JsonBool(camera.incomplete)},
          })
        );
      }
    }
    TouchEntries(metric, metricIndex);
    const auto index = static_cast<std::size_t>(place - entries.begin());
    if (entries.size() == mCount) {
      entries.pop_back();
    }
    entries.insert(entries.begin() + static_cast<std::ptrdiff_t>(index), Entry{value, std::move(row)});
  }

  JsonNode Peaks::Summary(
    const std::uint64_t effectsWithoutQueue
  ) const
  {
    const auto group = [](const char* metric, const char* stage, const char* unit, const Metric& from) {
      std::vector<JsonNode> rows;
      rows.reserve(from.entries.size());
      for (const auto& entry : from.entries) {
        rows.push_back(entry.row);
      }
      return online::JsonObject({
        {"metric", online::JsonString(metric)},
        {"stage", online::JsonString(stage)},
        {"unit", online::JsonString(unit)},
        {"readings", Integer(from.readings)},
        {"unavailable", Integer(from.unavailable)},
        {"rows", online::JsonArray(std::move(rows))},
      });
    };
    std::vector<JsonNode> groups;
    groups.reserve(mSamples.size() + 2);
    auto input = group("inputLatency", "sourceToFirstQueued", "ns", mInput);
    input.members.emplace_back("missingSource", Integer(mInput.missingSource));
    input.members.emplace_back("missingQueue", Integer(mInput.missingQueue));
    input.members.emplace_back("reversedTimes", Integer(mInput.reversed));
    groups.push_back(std::move(input));
    for (std::size_t i = 0; i < kPeakMetrics.size(); ++i) {
      const auto& metric = kPeakMetrics[i];
      auto summary = group(metric.metric, metric.stage, metric.unit, mSamples[i]);
      summary.members.emplace_back("order", online::JsonString(metric.order == PeakOrder::High ? "high" : "low"));
      groups.push_back(std::move(summary));
    }
    groups.push_back(group("simulation", "recentLongestTickDuration", "ms", mTickHistory));
    auto summary = online::JsonObject(
      {{"perMetricLimit", Integer(mCount)},
       {"inputEffectsWithoutQueue", Integer(effectsWithoutQueue)},
       {"metrics", online::JsonArray(std::move(groups))}}
    );
    if (mCameraBinUnits != 0) {
      summary.members.emplace_back("gpuByCameraDistance", CameraBins());
    }
    return summary;
  }
} // namespace scfa::performance
