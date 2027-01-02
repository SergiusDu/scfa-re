// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <random>
#include <source_location>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "JsonFields.h"
#include "PerformanceRecording_generated.h"
#include "Recording.h"
#include "../../src/moho/telemetry/PerformanceRecordingFrameExtentAndDigest.h"

namespace
{
  using scfa::performance::Inspect;
  using scfa::performance::JsonNode;
  using scfa::performance::Kind;
  using scfa::performance::Selection;
  using scfa::performance::Unsigned;

  constexpr std::string_view kHeader = R"({"type":"session","format":1,"metadata":{"build":"test-commit"}})"
                                       "\n";

  void Check(
    const bool condition,
    const std::string_view description,
    const std::source_location here = std::source_location::current()
  )
  {
    if (!condition) {
      throw std::runtime_error(std::string(description) + " at line " + std::to_string(here.line()));
    }
  }

  const JsonNode& Field(
    const JsonNode& value,
    const std::string& name
  )
  {
    const auto* field = value.Get(name);
    Check(field != nullptr, "missing field " + name);
    return *field;
  }

  std::uint64_t Count(
    const JsonNode& value,
    const std::string& name
  )
  {
    return Unsigned(Field(value, name), name);
  }

  /**
   * True: the field is a JSON number equal to `expected`, judged by kind before value. A missing, null or
   * other-kind field can never read as a measured value through a fallback, as JsonNode::Number would allow.
   */
  bool NumberEquals(
    const JsonNode& value,
    const std::string& name,
    const double expected
  )
  {
    const auto& field = Field(value, name);
    return field.kind == Kind::Number && field.number == expected;
  }

  std::string Sample(
    const unsigned sequence,
    const std::string_view position,
    const std::string_view trace = {},
    const std::string_view metrics = R"({"cpuCores":10.0})"
  )
  {
    return R"({"type":"sample","sequence":")" + std::to_string(sequence) + R"(","raw":{"metrics":)" +
      std::string(metrics) + R"(,"position":)" + std::string(position) + std::string(trace) + "}}\n";
  }

  std::string Trace(
    const std::string_view frames,
    const std::string_view losses = {}
  )
  {
    return R"(,"inputFrameTrace":{"frames":[)" + std::string(frames) + "]" + std::string(losses) + "}";
  }

  std::string Match(
    const std::uint64_t first,
    const std::uint64_t last
  )
  {
    return R"({"from":)" + std::to_string(first) + R"(,"to":)" + std::to_string(last) + "}";
  }

  struct Result
  {
    JsonNode summary;
    std::string records;
  };

  Result Read(
    const std::string& recording,
    const Selection& selection = {},
    const std::filesystem::path& folder = {}
  )
  {
    std::istringstream input(recording);
    std::ostringstream output;
    Inspect(input, output, selection, folder);
    auto result = output.str();
    const auto summaryStart = result.rfind('\n', result.size() - 2);
    const auto offset = summaryStart == std::string::npos ? 0 : summaryStart + 1;
    auto summary = scfa::online::ParseJson(result.substr(offset));
    Check(summary.has_value(), "the inspector emits a valid JSON summary");
    result.resize(offset);
    return {std::move(*summary), std::move(result)};
  }

  void RequireFailure(
    const std::string& recording,
    const std::string_view why,
    const Selection& selection = {}
  )
  {
    try {
      static_cast<void>(Read(recording, selection));
    } catch (const std::runtime_error& error) {
      Check(std::string_view(error.what()).find(why) != std::string_view::npos, error.what());
      return;
    }
    throw std::runtime_error("expected inspection to fail: " + std::string(why));
  }

  void FiltersPreserveSequenceAndReplayContext()
  {
    constexpr std::string_view menu = R"({"session":null,"gameTick":null,"playingReplay":false})";
    constexpr std::string_view initial =
      R"({"session":5,"gameTick":100,"playingReplay":true,"replaySegment":1,"replay":{"id":"game","fp":"one"}})";
    constexpr std::string_view afterSeek =
      R"({"session":5,"gameTick":100,"playingReplay":true,"replaySegment":2,"replay":{"id":"game","fp":"one"}})";
    constexpr std::string_view afterSeekAgain =
      R"({"session":5,"gameTick":100,"playingReplay":true,"replaySegment":2,"replay":{"fp":"one","id":"game"}})";
    constexpr std::string_view another = R"({"session":6,"gameTick":100,"playingReplay":true})";
    const auto stream = std::string(kHeader) + Sample(1, menu) + Sample(2, initial) + Sample(4, afterSeek) +
      Sample(5, afterSeekAgain) + Sample(6, another) + "{\"type\":\"end\",\"sequence\":\"8\"}\n";
    const auto filtered = Read(stream, {.session = 5, .segment = 2, .fromTick = 100, .toTick = 100, .limit = 1});
    Check(filtered.records == std::string(kHeader) + Sample(4, afterSeek), "selected sample and original header");
    const auto& summary = filtered.summary;
    Check(summary.String("status") == "complete", "terminal record accepted");
    Check(
      Count(summary, "samples") == 5 && Count(summary, "matched") == 2 && Count(summary, "emitted") == 1,
      "all samples scanned, with two matched and one emitted"
    );
    Check(Count(summary, "menuSamples") == 1 && Count(summary, "replaySamples") == 4, "menu and replay counts");
    Check(Count(summary, "missingSamples") == 3, "intermediate and terminal gaps");
    const auto& gaps = Field(summary, "gaps").items;
    Check(
      gaps.size() == 2 && scfa::online::ToJson(gaps[0]) == Match(3, 3) && scfa::online::ToJson(gaps[1]) == Match(7, 8),
      "exact missing sequence intervals"
    );
    const auto& references = Field(summary, "replayReferences").items;
    Check(
      references.size() == 2 && Count(references[1], "replaySegment") == 2 &&
        Field(references[1], "replay").String("id") == "game",
      "replay references deduplicate by value"
    );
    const auto bySequence = Read(stream, {.fromTick = 100, .toTick = 100, .fromSequence = 4, .toSequence = 6});
    Check(Count(bySequence.summary, "matched") == 3 && bySequence.records == kHeader, "inclusive bounds and summary");
    const auto menuOnly = Read(stream, {.limit = 20, .menu = true});
    Check(menuOnly.records == std::string(kHeader) + Sample(1, menu), "menu accepts null ticks only");
  }

  void ExactInputIdentityInWindowAndFrameTraces()
  {
    constexpr auto position = R"({"session":1,"gameTick":7})";
    constexpr auto trace =
      R"({"renderTick":7,"status":"queued","composedNs":9007199254741005,"queuedNs":9007199254741011,"effects":[{"id":9007199254740992,"sourceNs":9007199254740990},{"id":"9007199254740993","sourceNs":9007199254740993,"pollNs":9007199254740994,"deliveredNs":9007199254741000}]})";
    const auto frameSample = Sample(1, position, Trace(trace));
    const auto windowSample =
      Sample(2, position, R"(,"inputWindowTrace":{"receipts":[{"id":"18446744073709551615","result":"rejected"}]})");
    const auto stream = std::string(kHeader) + frameSample + windowSample;
    const auto result = Read(stream, {.inputId = 9007199254740993, .limit = 1, .frameStages = true});
    Check(result.records == std::string(kHeader) + frameSample, "adjacent IDs remain distinct");
    const auto& frames = Field(result.summary, "inputFrameStages");
    const auto& stages = Field(frames, "stages");
    Check(
      Count(frames, "firstQueuedEvents") == 1 && Count(Field(stages, "sourceToPoll"), "maxNs") == 1 &&
        Count(Field(stages, "sourceToQueue"), "maxNs") == 18,
      "numeric timestamps retain 64-bit precision"
    );
    const auto rejected = Read(stream, {.inputId = UINT64_MAX, .limit = 1});
    Check(rejected.records == std::string(kHeader) + windowSample, "maximum event ID matches a window-only record");

    const auto wrongStamp = Sample(
      1,
      position,
      Trace(R"({"status":"queued","renderTick":7,"composedNs":"n/a","effects":[{"id":"9007199254740993"}]})")
    );
    RequireFailure(std::string(kHeader) + wrongStamp, "composedNs for event 9007199254740993", {.frameStages = true});
  }

  void FirstQueueUsesTheFramesPositionAndReportsUnavailableEnds()
  {
    constexpr auto before =
      R"({"renderTick":12,"status":"queued","composedNs":40,"queuedNs":45,"effects":[{"id":"1","sourceNs":10,"pollNs":20,"deliveredNs":30}]})";
    constexpr auto frames = R"(
      {"renderTick":20,"status":"queued","effects":[{"id":"1"}]},
      {"renderTick":20,"status":"rejected","effects":[{"id":"2"}]},
      {"renderTick":21,"status":"queued","composedNs":150,"queuedNs":210,"effects":[{"id":"2","sourceNs":100,"pollNs":110,"deliveredNs":130}]},
      {"renderTick":22,"status":"queued","composedNs":215,"queuedNs":250,"effects":[{"id":"3","sourceNs":null,"pollNs":200,"deliveredNs":220}]},
      {"renderTick":23,"status":"queued","effects":[{"id":"2"}]},
      {"renderTick":24,"status":"occluded","effects":[{"id":"4"}]},
      {"renderTick":24,"status":"unavailable","effects":[{"id":"5"}]},
      {"renderTick":30,"status":"queued","effects":[{"id":"4"}]}
    )";
    std::string packed(frames);
    std::erase(packed, '\n');
    const auto stream = std::string(kHeader) + Sample(1, R"({"session":5,"gameTick":999})", Trace(before)) +
      Sample(3,
             R"({"session":5,"gameTick":1000})",
             Trace(packed, R"(,"capacityUnavailable":4,"storageUnavailable":2)"));
    const auto result = Read(stream, {.session = 5, .fromTick = 19, .toTick = 25, .frameStages = true});
    const auto& reading = Field(result.summary, "inputFrameStages");
    Check(
      Count(result.summary, "matched") == 0 && Count(result.summary, "missingSamples") == 1,
      "frames use their own tick and recording gaps remain visible"
    );
    Check(
      Count(reading, "firstQueuedEvents") == 2 && Count(reading, "repeatedQueuedEffects") == 2 &&
        Count(reading, "eventsWithoutRecordedQueue") == 1,
      "first queue deduplicates throughout the recording"
    );
    Check(
      Count(reading, "capacityUnavailable") == 4 && Count(reading, "storageUnavailable") == 2,
      "batch losses retain session and sequence scope"
    );
    const auto& results = Field(reading, "presentResults");
    Check(
      Count(results, "queued") == 4 && Count(results, "rejected") == 1 && Count(results, "occluded") == 1 &&
        Count(results, "unavailable") == 1,
      "present status counts distinct frames"
    );
    const auto& stages = Field(reading, "stages");
    const auto& queue = Field(stages, "compositionToQueue");
    Check(
      Count(queue, "p50Ns") == 35 && Count(queue, "p95Ns") == 60 && Count(queue, "p99Ns") == 60 &&
        Count(queue, "maxNs") == 60,
      "nearest-rank nanosecond distributions"
    );
    const auto& overall = Field(stages, "sourceToQueue");
    Check(
      Count(overall, "samples") == 1 && Count(overall, "p50Ns") == 110 && Count(overall, "startTimeMissing") == 1,
      "missing start timestamps do not add durations"
    );
    Check(Count(Field(stages, "deliveryToComposition"), "reversedTimes") == 1, "reversed timestamps reported");
  }

  void ReplayBatchCanContainAnEarlierSeekEpoch()
  {
    constexpr auto frames =
      R"({"renderTick":12,"replaySeekEpoch":3,"status":"queued","composedNs":30,"queuedNs":40,"effects":[{"id":"1","sourceNs":10,"pollNs":12,"deliveredNs":15}]},)"
      R"({"renderTick":12,"replaySeekEpoch":4,"status":"queued","composedNs":110,"queuedNs":130,"effects":[{"id":"2","sourceNs":70,"pollNs":75,"deliveredNs":80}]})";
    const auto stream = std::string(kHeader) +
      Sample(1, R"({"session":5,"gameTick":12,"replaySegment":5})", Trace(frames, R"(,"capacityUnavailable":3)"));
    const auto result = Read(stream, {.segment = 4, .fromTick = 12, .toTick = 12, .frameStages = true});
    const auto& summary = Field(result.summary, "inputFrameStages");
    const auto& total = Field(Field(summary, "stages"), "sourceToQueue");
    Check(
      Count(result.summary, "matched") == 0 && Count(summary, "firstQueuedEvents") == 1 &&
        Count(summary, "capacityUnavailable") == 3 && Count(total, "maxNs") == 30,
      "frame epoch controls membership even across a mixed replay batch"
    );
  }

  void MenuFramesAreDistinctFromTheFirstGameTick()
  {
    constexpr auto frames = R"({"renderTick":null,"status":"queued","composedNs":35,"queuedNs":40,)"
                            R"("effects":[{"id":"1","sourceNs":10,"pollNs":12,"deliveredNs":15}]},)"
                            R"({"renderTick":0,"status":"queued","composedNs":45,"queuedNs":50,)"
                            R"("effects":[{"id":"2","sourceNs":10,"pollNs":12,"deliveredNs":15}]})";
    const auto stream = std::string(kHeader) + Sample(1, R"({"gameTick":null})", Trace(frames));
    const auto menu = Read(stream, {.menu = true, .frameStages = true});
    const auto& menuFrames = Field(menu.summary, "inputFrameStages");
    const auto& menuTiming = Field(Field(menuFrames, "stages"), "sourceToQueue");
    Check(
      Count(menuFrames, "firstQueuedEvents") == 1 && Count(menuTiming, "maxNs") == 30,
      "menu selection must include an effect without a render tick"
    );

    const auto firstTick = Read(stream, {.fromTick = 0, .toTick = 0, .frameStages = true});
    const auto& gameFrames = Field(firstTick.summary, "inputFrameStages");
    const auto& gameTiming = Field(Field(gameFrames, "stages"), "sourceToQueue");
    Check(
      Count(gameFrames, "firstQueuedEvents") == 1 && Count(gameTiming, "maxNs") == 40,
      "game tick zero must remain selectable even in a menu sample"
    );
  }

  void ALaterQueueCompletesEvidenceWithMissingEndpoints()
  {
    constexpr auto position = R"({"session":5,"gameTick":12})";
    constexpr auto first = R"({"renderTick":12,"status":"skipped","effects":[{"id":"8"}]})";
    constexpr auto last =
      R"({"renderTick":14,"status":"queued","composedNs":35,"queuedNs":null,"effects":[{"id":"8","sourceNs":10,"pollNs":12,"deliveredNs":15}]})";
    const auto stream =
      std::string(kHeader) + Sample(1, position, Trace(first)) + Sample(2, position) + Sample(4, position, Trace(last));
    const auto result = Read(stream, {.frameStages = true});
    const auto& summary = Field(result.summary, "inputFrameStages");
    const auto& total = Field(Field(summary, "stages"), "sourceToQueue");
    Check(
      Count(result.summary, "missingSamples") == 1 && Count(summary, "firstQueuedEvents") == 1 &&
        Count(summary, "eventsWithoutRecordedQueue") == 0 && Count(summary, "missingTraceBatches") == 1,
      "later queue retires the earlier attempt without hiding gaps or missing batches"
    );
    Check(
      Count(total, "endTimeMissing") == 1 && Count(total, "samples") == 0 && Field(total, "p99Ns").kind == Kind::Null,
      "missing queue timestamp leaves percentile unavailable"
    );
  }

  void AccountsForAcquisitionsWithoutARecordedFrame()
  {
    const auto acquisitions = Sample(
      1,
      R"({"session":5,"gameTick":12})",
      R"(,"inputWindowTrace":{"receipts":[{"id":"1","stage":"acquired"},)"
      R"({"id":"2","stage":"acquired"},{"id":"3","stage":"acquired"}],)"
      R"("capacityUnavailable":2,"storageUnavailable":1})"
    );
    constexpr auto frames = R"({"renderTick":14,"status":"queued","composedNs":35,"queuedNs":40,)"
                            R"("effects":[{"id":"1","sourceNs":10,"pollNs":12,"deliveredNs":15}]},)"
                            R"({"renderTick":14,"status":"skipped","effects":[{"id":"3"}]})";
    const auto stream =
      std::string(kHeader) + acquisitions + Sample(2, R"({"session":5,"gameTick":14})", Trace(frames));
    const auto reading = Read(stream, {.fromTick = 12, .toTick = 12, .frameStages = true});
    const auto& summary = Field(reading.summary, "inputFrameStages");
    Check(
      Count(summary, "acquiredEvents") == 3 && Count(summary, "acquiredWithoutRecordedFrame") == 1,
      "a frame receipt outside the selected tick still establishes frame evidence for an acquisition"
    );
    Check(
      Count(summary, "windowCapacityUnavailable") == 2 && Count(summary, "windowStorageUnavailable") == 1,
      "window trace losses stay visible separately from missing frame evidence"
    );

    const auto single = Read(stream, {.inputId = 2, .frameStages = true});
    const auto& input = Field(single.summary, "inputFrameStages");
    Check(
      Count(input, "acquiredEvents") == 1 && Count(input, "acquiredWithoutRecordedFrame") == 1,
      "a selected input with no frame receipt remains visible in the summary"
    );
  }

  void SummarizesHandlerAndCameraCheckpoints()
  {
    std::string window = R"(,"inputWindowTrace":{"receipts":[
      {"id":"17","stage":"wheelHandlerEntered","deliveredNs":100,"checkpointNs":103},
      {"id":"17","stage":"wheelCursorReady","deliveredNs":100,"checkpointNs":127},
      {"id":"17","stage":"wheelUiPassed","deliveredNs":100,"checkpointNs":139},
      {"id":"17","stage":"wheelZoomAttributed","deliveredNs":100,"checkpointNs":141},
      {"id":"17","stage":"shellHandlerAccepted","eventKind":"wheel","deliveredNs":100,"checkpointNs":145},
      {"id":"17","stage":"wheelZoomApplied","deliveredNs":100,"checkpointNs":150},
      {"id":"18","stage":"wheelHandlerEntered","deliveredNs":200,"checkpointNs":202},
      {"id":"18","stage":"wheelCursorReady","deliveredNs":200,"checkpointNs":205},
      {"id":"18","stage":"wheelUiConsumed","deliveredNs":200,"checkpointNs":209},
      {"id":"19","stage":"shellHandlerDeclined","eventKind":"keyDown","deliveredNs":300,"checkpointNs":313}
    ]})";
    std::erase(window, '\n');
    const auto input = std::string(kHeader) + Sample(1, R"({"gameTick":11,"session":1})", window);
    const auto result = Read(
      input +
        Sample(
          2,
          R"({"gameTick":12,"session":1})",
          Trace(R"({"renderTick":12,"status":"queued","composedNs":160,"queuedNs":170,"effects":[{"id":"17"}]})")
        ),
      {.session = 1, .fromTick = 10, .toTick = 13, .frameStages = true}
    );
    const auto& windowStages = Field(Field(result.summary, "inputFrameStages"), "windowStages");
    const auto& handlers = Field(windowStages, "deliveryToHandlerReturn");
    Check(
      Count(Field(handlers, "wheel"), "p50Ns") == 45 && Count(Field(handlers, "keyDown"), "p50Ns") == 13,
      "handler times remain separated by event kind"
    );
    const auto& wheel = Field(windowStages, "wheel");
    Check(
      Count(wheel, "uiConsumed") == 1 && Count(Field(wheel, "uiPassedToZoomDecision"), "samples") == 1,
      "a UI-consumed wheel event never contributes a camera sample"
    );
    Check(Count(Field(wheel, "handlerEntryToCursorReady"), "maxNs") == 24, "cursor work has its own interval");
    Check(
      Count(Field(wheel, "zoomAttributedToComposition"), "p50Ns") == 19,
      "camera decision is matched to the frame in a later recording sample"
    );
    Check(
      Count(Field(wheel, "zoomAttributedToApplication"), "p50Ns") == 9 &&
        Count(Field(wheel, "zoomAppliedToComposition"), "p50Ns") == 10,
      "camera motion and frame composition remain separate"
    );

    RequireFailure(
      input + Sample(2, R"({"gameTick":12,"session":1})", window),
      "duplicate wheelHandlerEntered for input 17",
      {.frameStages = true}
    );
    const auto wrongDelivery = Sample(
      1,
      R"({"gameTick":11,"session":1})",
      R"(,"inputWindowTrace":{"receipts":[{"id":"17","stage":"wheelHandlerEntered","deliveredNs":100},)"
      R"({"id":"17","stage":"wheelCursorReady","deliveredNs":101}]})"
    );
    RequireFailure(
      std::string(kHeader) + wrongDelivery,
      "different delivery time at wheelCursorReady for input 17",
      {.frameStages = true}
    );
  }

  void SeparatesDoubleClickSearchFromSelectionCommit()
  {
    std::string window = R"(,"inputWindowTrace":{"receipts":[
      {"id":"21","stage":"doubleClickHandlerEntered","deliveredNs":100,"checkpointNs":103},
      {"id":"21","stage":"doubleClickCursorReady","deliveredNs":100,"checkpointNs":110},
      {"id":"21","stage":"doubleClickSelectionStarted","deliveredNs":100,"checkpointNs":120},
      {"id":"21","stage":"doubleClickCandidatesReady","deliveredNs":100,"checkpointNs":140},
      {"id":"21","stage":"doubleClickSelectionCommitted","deliveredNs":100,"checkpointNs":143},
      {"id":"22","stage":"doubleClickHandlerEntered","deliveredNs":200,"checkpointNs":202},
      {"id":"22","stage":"doubleClickCursorReady","deliveredNs":200,"checkpointNs":210},
      {"id":"23","stage":"doubleClickSelectionStarted","deliveredNs":300,"checkpointNs":320}
    ]})";
    std::erase(window, '\n');
    const auto input = std::string(kHeader) + Sample(1, R"({"gameTick":11})", window);
    const auto report = Read(input, {.frameStages = true});
    const auto& stages = Field(Field(report.summary, "inputFrameStages"), "windowStages");
    const auto& doubleClick = Field(stages, "doubleClick");
    const auto& search = Field(doubleClick, "selectionStartToCandidatesReady");
    const auto& commit = Field(doubleClick, "candidatesReadyToSelectionCommit");
    Check(
      Count(search, "p50Ns") == 20 && Count(commit, "p50Ns") == 3, "search and selection commit are measured separately"
    );
    Check(
      Count(doubleClick, "noSelectionStart") == 1 && Count(search, "endTimeMissing") == 1,
      "a missing selection start and an incomplete search stay distinct"
    );
    Check(
      Count(Field(doubleClick, "cursorReadyToSelectionStart"), "p50Ns") == 10 &&
        Count(Field(doubleClick, "handlerEntryToCursorReady"), "samples") == 2,
      "a double click keeps its cursor work independent of whether it reaches selection"
    );
  }

  void RecoversOnlyCompleteLines()
  {
    const auto prefix = std::string(kHeader) + Sample(1, R"({"gameTick":9})");
    const auto interrupted = Read(prefix);
    Check(interrupted.summary.String("status") == "interrupted", "unclosed flushed prefix is readable");
    const auto partial = Read(prefix + "{\"type\":\"sample\",\"sequence\":\"2\",");
    Check(
      partial.summary.String("status") == "partial-tail" && Count(partial.summary, "samples") == 1,
      "torn final line cannot claim a saved sample"
    );
    const auto acrossBlocks = std::string(70'000, ' ') + prefix;
    Check(Read(acrossBlocks).summary.String("status") == "interrupted", "complete record crossing a block");
    RequireFailure("{\"type\":\"session\",\"format\":2,\"metadata\":{}}\n", "unsupported recording format");
    RequireFailure(prefix + "{broken}\n", "line 3:");
    RequireFailure(prefix + Sample(1, R"({"gameTick":9})"), "sequence 1 does not follow 1");
    RequireFailure(
      prefix + "{\"type\":\"end\",\"sequence\":\"1\"}\n" + Sample(2, R"({"gameTick":10})"), "follows the terminal"
    );
    RequireFailure(
      std::string(kHeader) + Sample(1, R"({"gameTick":9,"gameTick":10})"), "duplicate JSON field gameTick"
    );
    RequireFailure(std::string(kHeader) + Sample(1, R"({"gameTick":9,"bad":"\q"})"), "invalid JSON string escape");
    RequireFailure(std::string(kHeader) + Sample(1, R"({"gameTick":9,"number":2e9999})"), "finite range");
  }

  const JsonNode& PeakMetric(
    const JsonNode& summary,
    const std::string_view stage
  )
  {
    for (const auto& metric : Field(Field(summary, "peaks"), "metrics").items) {
      if (metric.String("stage") == stage) {
        return metric;
      }
    }
    throw std::runtime_error("missing peak stage " + std::string(stage));
  }

  void TraceOnlyBeatsKeepInputEvidenceWithoutAddingMissingMetricReadings()
  {
    constexpr auto position = R"({"session":5,"gameTick":12})";
    constexpr auto frame =
      R"({"renderTick":12,"status":"queued","queuedNs":110,"effects":[{"id":"1","sourceNs":100}]})";
    const auto traceOnly = R"(,"metricsCollected":false)" + Trace(frame);
    const auto stream =
      std::string(kHeader) + Sample(1, position) + Sample(2, position, traceOnly, "{}") + Sample(3, position);
    const auto reading = Read(stream, {.peakCount = 2, .frameStages = true});
    Check(
      Count(reading.summary, "samples") == 3 && Count(reading.summary, "metricSamples") == 2,
      "records and metric samples have distinct counts"
    );
    const auto& cpu = PeakMetric(reading.summary, "coresInUse");
    Check(
      Count(cpu, "readings") == 2 && Count(cpu, "unavailable") == 0, "the trace beat is not a missing metric reading"
    );
    Check(
      Count(Field(reading.summary, "inputFrameStages"), "firstQueuedEvents") == 1,
      "the frame still establishes input evidence"
    );
    RequireFailure(std::string(kHeader) + Sample(1, position, traceOnly), "trace-only record must have empty metrics");
    RequireFailure(
      std::string(kHeader) + Sample(1, position, R"(,"metricsCollected":1)"), "metricsCollected must be a boolean"
    );
  }

  void PeaksRankTheFirstQueueAndUseOriginalFrameAndSamplePositions()
  {
    constexpr auto position =
      R"({"session":5,"gameTick":100,"replaySegment":2,"replay":{"kind":"local","source":"episode"}})";
    constexpr auto menu = R"({"gameTick":null})";
    constexpr auto before =
      R"({"renderTick":91,"replaySeekEpoch":0,"status":"queued","queuedNs":110,"effects":[{"id":"1","sourceNs":100}]})";
    constexpr auto first =
      R"({"renderTick":98,"replaySeekEpoch":1,"status":"queued","queuedNs":130,"effects":[{"id":"1","sourceNs":100},{"id":"9007199254740992","sourceNs":100},{"id":"9007199254740993","sourceNs":100},{"id":"2"},{"id":"3","sourceNs":140}]})";
    constexpr auto second =
      R"({"renderTick":99,"replaySeekEpoch":1,"status":"queued","drawStartedNs":120,"composedNs":160,"queuedNs":170,"effects":[{"id":"9007199254740992","sourceNs":100},{"id":"4","sourceNs":110,"pollNs":112,"deliveredNs":115,"witnesses":["camera"]}]})";
    constexpr auto skipped =
      R"({"renderTick":99,"replaySeekEpoch":1,"status":"skipped","effects":[{"id":"5","sourceNs":100}]})";
    const std::string stream =
      std::string(kHeader) + Sample(1, position, Trace(before), R"({"fps":0})") +
      Sample(
        2,
        position,
        Trace(std::string(first) + ',' + second + ',' + skipped),
        R"({"frameMs":40.5,"fps":60,"cpuCores":3.5,"speedRatio":0.7,"scene":{"ticks":[{"ageSeconds":0.5,"tickMs":90.25},{"ageSeconds":0.2,"tickMs":8}]}})"
      ) +
      Sample(
        3,
        position,
        {},
        R"({"frameMs":40.5,"fps":42,"cpuCores":4,"speedRatio":0.8,"memoryBytes":"9007199254740993","scene":{"net":{"last":{"pingMs":15,"depthSteps":-2}}}})"
      ) +
      Sample(4, menu, {}, R"({"frameMs":70,"cpuCores":null})") + "{torn";

    const auto selected = Read(stream, {.session = 5, .segment = 2, .peakCount = 3});
    Check(
      selected.summary.String("status") == "partial-tail" && selected.records == kHeader, "report only complete samples"
    );
    const auto& input = PeakMetric(selected.summary, "sourceToFirstQueued");
    Check(
      input.String("unit") == "ns" && Count(input, "readings") == 3 && Count(input, "unavailable") == 2 &&
        Count(input, "reversedTimes") == 1,
      "available first queues exclude earlier segments, repeats and invalid endpoints"
    );
    Check(
      Count(Field(selected.summary, "peaks"), "inputEffectsWithoutQueue") == 1, "unmatched frame evidence is explicit"
    );
    const auto& rows = Field(input, "rows").items;
    Check(
      rows.size() == 3 && Count(rows[0], "value") == 60 && Count(rows[0], "gameTick") == 99 &&
        Count(rows[0], "sequence") == 2 && Count(rows[0], "frameIndex") == 1 && Count(rows[0], "replaySegment") == 2 &&
        rows[0].String("eventId") == "4" && Field(rows[0], "replay").String("source") == "episode",
      "the top input peak reports its actual frame and replay"
    );
    Check(
      rows[1].String("eventId") == "9007199254740992" && rows[2].String("eventId") == "9007199254740993" &&
        Count(rows[1], "value") == 30,
      "input tie order and 64-bit identities are stable"
    );
    const auto& sources = Field(rows[0], "witnesses").items;
    Check(
      sources.size() == 1 && sources.front().text == "camera" && Field(rows[1], "witnesses").kind == Kind::Null,
      "only a recorded witness is named"
    );
    const auto& timing = Field(rows[0], "stageNs");
    Check(
      Count(timing, "sourceToPoll") == 2 && Count(timing, "pollToDelivery") == 3 &&
        Count(timing, "deliveryToDrawStart") == 5 && Count(timing, "drawStartToComposition") == 40 &&
        Count(timing, "deliveryToComposition") == 45 && Count(timing, "compositionToQueue") == 10 &&
        Field(Field(rows[1], "stageNs"), "drawStartToComposition").kind == Kind::Null,
      "peak reports measured phases and leaves older missing endpoints unavailable"
    );

    const auto& frames = PeakMetric(selected.summary, "averageDuration");
    const auto& frameRows = Field(frames, "rows").items;
    Check(
      frames.String("unit") == "ms" && frameRows.size() == 2 && frameRows[0].Number("value") == 40.5 &&
        Count(frameRows[0], "sequence") == 2 && Count(frameRows[1], "sequence") == 3 &&
        Count(frameRows[0], "gameTick") == 100 && frameRows[0].String("tickSource") == "sample",
      "sample peak provenance and tie order"
    );
    const auto& cpu = PeakMetric(selected.summary, "coresInUse");
    const auto& sim = PeakMetric(selected.summary, "speed");
    const auto& ticks = PeakMetric(selected.summary, "recentLongestTickDuration");
    Check(
      cpu.String("unit") == "cores" && Field(cpu, "rows").items.front().Number("value") == 4.0 &&
        sim.String("unit") == "ratio" && Field(sim, "rows").items.front().Number("value") == 0.8,
      "CPU and simulation retain their serialized units"
    );
    const auto& fps = PeakMetric(selected.summary, "lowestFps");
    const auto& rtt = PeakMetric(selected.summary, "sampleRtt");
    const auto& depth = PeakMetric(selected.summary, "interpolationDepth");
    const auto& memory = PeakMetric(selected.summary, "processUsage");
    Check(
      fps.String("order") == "low" && Count(fps, "readings") == 3 && Count(fps, "unavailable") == 0 &&
        NumberEquals(Field(fps, "rows").items[0], "value", 0.0) &&
        Count(Field(fps, "rows").items[0], "sequence") == 1 && Count(Field(fps, "rows").items[1], "value") == 42 &&
        Count(Field(rtt, "rows").items[0], "value") == 15 && Count(rtt, "unavailable") == 2 &&
        Field(depth, "rows").items[0].Number("value") == -2.0 &&
        Count(Field(memory, "rows").items[0], "value") == 9'007'199'254'740'993u,
      "catalog handles low measurements including a measured zero, optional network, signed steps and exact byte counts"
    );
    const auto& longest = Field(ticks, "rows").items.front();
    Check(
      ticks.String("unit") == "ms" && longest.Number("value") == 90.25 && longest.Number("ageSeconds") == 0.5 &&
        Field(longest, "gameTick").kind == Kind::Null && Count(longest, "sampleGameTick") == 100,
      "tick history keeps its age but does not claim a simulation tick ID"
    );

    const auto capped = Read(stream, {.peakCount = 1});
    const auto& largest = Field(PeakMetric(capped.summary, "averageDuration"), "rows").items;
    Check(
      largest.size() == 1 && largest[0].Number("value") == 70 && Field(largest[0], "gameTick").kind == Kind::Null,
      "report cap keeps the highest value with an explicitly absent game tick"
    );
    const auto tick = Read(stream, {.segment = 2, .fromTick = 98, .toTick = 98, .peakCount = 1, .frameStages = true});
    Check(
      Count(PeakMetric(tick.summary, "sourceToFirstQueued"), "readings") == 2 &&
        Count(PeakMetric(tick.summary, "averageDuration"), "readings") == 0 &&
        Count(Field(tick.summary, "inputFrameStages"), "firstQueuedEvents") == 4,
      "frame and sample tick filters keep their meanings"
    );
  }
  void CameraChangesCarryThroughFiltersAndGroupStableZoomWindows()
  {
    const auto recording =
      std::string(kHeader) +
      Sample(
        1,
        R"({"gameTick":10,"session":1})",
        R"(,"sessionContext":{"mapId":"maps/test/test.scmap"},"cameraTrace":{"firstRevision":1,"lastRevision":1,"changes":[{"revision":1,"distance":100,"focus":[0,1,30]}]})",
        R"({"gpuMs":12})"
      ) +
      Sample(
        2,
        R"({"gameTick":11})",
        R"(,"cameraTrace":{"firstRevision":1,"lastRevision":1,"changes":[]})",
        R"({"gpuMs":16})"
      ) +
      Sample(
        3,
        R"({"gameTick":12})",
        R"(,"cameraTrace":{"firstRevision":1,"lastRevision":2,"changes":[{"revision":2,"distance":220}]})",
        R"({"gpuMs":40})"
      ) +
      Sample(
        4,
        R"({"gameTick":13})",
        R"(,"cameraTrace":{"firstRevision":2,"lastRevision":2,"changes":[]})",
        R"({"gpuMs":25})"
      ) +
      Sample(5, R"({"gameTick":14})", {}, R"({"gpuMs":4})");
    const auto report = Read(recording, {.fromTick = 11, .peakCount = 3, .cameraBinUnits = 100});
    const auto& context = Field(report.summary, "sessionContext");
    Check(
      Count(context, "session") == 1 && Count(context, "sequence") == 1 &&
        Field(context, "values").String("mapId") == "maps/test/test.scmap",
      "the context preceding a selected interval is retained"
    );
    const auto& peaks = Field(report.summary, "peaks");
    const auto& grouped = Field(peaks, "gpuByCameraDistance");
    const auto& bins = Field(grouped, "bins").items;
    Check(bins.size() == 2, "two camera distance bins");
    Check(
      Count(grouped, "unavailableWindows") == 1 && Count(grouped, "mixedWindows") == 1 &&
        Count(bins[0], "fromDistance") == 100 && Count(bins[0], "windows") == 1 &&
        bins[0].Number("meanWindowGpuMs") == 16 && Count(bins[1], "fromDistance") == 200 &&
        bins[1].Number("meanWindowGpuMs") == 25,
      "camera deltas before the filter restore the pose and mixed zoom stays out of stable bins"
    );
    const auto& gpu = PeakMetric(report.summary, "averageGpuWork");
    const auto& camera = Field(Field(gpu, "rows").items[0], "cameraWindow");
    Check(
      camera.Number("nearDistance") == 100 && camera.Number("farDistance") == 220,
      "the highest GPU peak retains its full camera distance range"
    );
  }

  void CameraGroupingRejectsUncoveredRevisionsAndMixedSeekEpochs()
  {
    const std::string recording =
      std::string(kHeader) +
      Sample(
        1,
        R"({"gameTick":20})",
        R"(,"cameraTrace":{"firstRevision":1,"lastRevision":1,"changes":[{"revision":1,"view":5,"replaySeekEpoch":0,"distance":120}]})",
        R"({"gpuMs":8})"
      ) +
      Sample(
        3,
        R"({"gameTick":22})",
        R"(,"cameraTrace":{"firstRevision":2,"lastRevision":3,"changes":[{"revision":3,"view":5,"replaySeekEpoch":0,"distance":130}]})",
        R"({"gpuMs":30})"
      ) +
      Sample(
        4,
        R"({"gameTick":23})",
        R"(,"cameraTrace":{"firstRevision":3,"lastRevision":4,"changes":[{"revision":4,"view":5,"replaySeekEpoch":1,"distance":140}]})",
        R"({"gpuMs":40})"
      ) +
      Sample(
        5,
        R"({"gameTick":24})",
        R"(,"cameraTrace":{"firstRevision":4,"lastRevision":4,"changes":[]})",
        R"({"gpuMs":12})"
      );
    const auto report = Read(recording, {.peakCount = 3, .cameraBinUnits = 100});
    const auto& grouped = Field(Field(report.summary, "peaks"), "gpuByCameraDistance");
    const auto& bins = Field(grouped, "bins").items;
    Check(
      Count(grouped, "unavailableWindows") == 1 && Count(grouped, "mixedWindows") == 1 && bins.size() == 1 &&
        Count(bins[0], "windows") == 2 && bins[0].Number("meanWindowGpuMs") == 10,
      "a later baseline restores subsequent windows while gaps and mixed epochs stay out of stable GPU bins"
    );
  }

  /**
   * A stored companion name is a plan made at bind, not a claim about a file. Beside the recording itself the
   * inspector observes only whether a regular file stands under that one basename in that folder: present is
   * `found` whatever its bytes, absent is `notFound`, a name that is not one basename is `invalidName` without
   * any lookup outside the folder, and anything else there is `notAFile`. Without a folder nothing is
   * observed, and older metadata with no companion name observes nothing either.
   */
  void CompanionSiblingIsObservedBesideTheRecording()
  {
    std::error_code error;
    const auto root = std::filesystem::temp_directory_path(error) /
      ("scfa-recording-companion-" + std::to_string(std::random_device{}()));
    Check(!error, "temporary folder for the companion sibling");
    Check(std::filesystem::create_directory(root, error) && !error, "the temporary root is new");
    struct RootGuard
    {
      const std::filesystem::path& path;
      ~RootGuard()
      {
        std::error_code ignored;
        std::filesystem::remove_all(path, ignored);
      }
    };
    const RootGuard guard{root};
    const auto folder = root / "recording";
    Check(std::filesystem::create_directories(folder, error) && !error, "the recording folder exists");
    const auto writeTiny = [](const std::filesystem::path& file) {
      std::ofstream out(file, std::ios::binary);
      out << 'x';
      Check(out.good(), "tiny sibling bytes written");
    };
    const auto streamWith = [](const std::string& replay) {
      const std::string position =
        "{\"session\":5,\"gameTick\":100,\"playingReplay\":true,\"replaySegment\":1,\"replay\":" + replay + "}";
      return std::string(kHeader) + Sample(1, position);
    };
    const auto companionOf = [&](const std::string& recording, const std::filesystem::path& inspected) {
      const auto result = Read(recording, {}, inspected);
      const auto& references = Field(result.summary, "replayReferences").items;
      Check(references.size() == 1, "one replay reference in the summary");
      return Field(references[0], "companion");
    };
    const auto fileOf = [](const JsonNode& companion) {
      return companion.kind == Kind::Object ? std::optional<std::string>(companion.String("file")) : std::nullopt;
    };

    const auto planned = streamWith(R"({"kind":"localFile","companionName":"match.SCFAReplay"})");
    writeTiny(folder / "match.SCFAReplay");
    Check(
      fileOf(companionOf(planned, folder)).value_or("") == "found",
      "a regular sibling is found by presence alone, its bytes unverified"
    );
    Check(std::filesystem::remove(folder / "match.SCFAReplay", error) && !error, "the sibling is taken away");
    Check(fileOf(companionOf(planned, folder)).value_or("") == "notFound", "an absent sibling is notFound");

    writeTiny(root / "outside.SCFAReplay");
    const auto escaping = streamWith(R"({"kind":"localFile","companionName":"../outside.SCFAReplay"})");
    Check(
      fileOf(companionOf(escaping, folder)).value_or("") == "invalidName",
      "a name escaping the folder is invalid even though that file exists"
    );

    error.clear();
    Check(
      std::filesystem::create_directories(folder / "dir.SCFAReplay", error) && !error, "a directory sibling exists"
    );
    const auto directory = streamWith(R"({"kind":"localFile","companionName":"dir.SCFAReplay"})");
    Check(fileOf(companionOf(directory, folder)).value_or("") == "notAFile", "a directory sibling is notAFile");

    writeTiny(folder / "link-target.bin");
    std::filesystem::create_symlink(folder / "link-target.bin", folder / "link.SCFAReplay", error);
    if (!error) {
      const auto link = streamWith(R"({"kind":"localFile","companionName":"link.SCFAReplay"})");
      Check(
        fileOf(companionOf(link, folder)).value_or("") == "notAFile",
        "a symlink sibling is notAFile, its target not followed"
      );
    }

    writeTiny(folder / "match.SCFAReplay");
    const auto withoutFolder = Read(planned);
    const auto& bareReferences = Field(withoutFolder.summary, "replayReferences").items;
    Check(bareReferences.size() == 1, "one replay reference without a folder");
    Check(
      Field(bareReferences[0], "companion").kind == Kind::Null, "without a folder the companion observation stays null"
    );
    Check(
      Field(bareReferences[0], "replay").String("companionName") == "match.SCFAReplay",
      "the stored name stays in the reference when nothing is observed"
    );

    const auto older = Read(streamWith(R"({"id":"game","fp":"one"})"), {}, folder);
    const auto& olderReferences = Field(older.summary, "replayReferences").items;
    Check(olderReferences.size() == 1, "one replay reference in older metadata");
    Check(
      Field(olderReferences[0], "companion").kind == Kind::Null,
      "older metadata without a companion name observes nothing beside a present file"
    );

    const auto namedNull = Read(streamWith(R"({"kind":"localFile","companionName":null})"), {}, folder);
    const auto& nullReferences = Field(namedNull.summary, "replayReferences").items;
    Check(nullReferences.size() == 1, "one replay reference with a null name");
    Check(Field(nullReferences[0], "companion").kind == Kind::Null, "a null companion name observes nothing");
  }

  namespace wire = moho::perfpanel::recording;

  /**
   * A typed recording made in memory, frame by frame, as the game writes one.
   */
  class TypedRecordingBytes
  {
  public:
    TypedRecordingBytes()
    {
      const auto commit = buffer_.CreateString("test-commit");
      const auto identity = buffer_.CreateString("test-build");
      const auto facts = wire::CreateBuildFacts(buffer_, commit, identity, false);
      const auto header = wire::CreateHeader(
        buffer_,
        facts,
        flatbuffers::Offset<wire::GraphicsFacts>{},
        flatbuffers::Optional<std::uint32_t>{},
        flatbuffers::Optional<std::int32_t>{},
        0
      );
      AppendFrame(wire::RecordBody::Header, header.Union());
    }

    void AppendSample(
      const std::uint64_t sequence,
      const std::int32_t gameTick,
      const wire::Limit limit = wire::Limit::Cpu,
      const wire::Wait wait = wire::Wait::Data,
      const flatbuffers::Optional<double> frameMs = {},
      const flatbuffers::Optional<double> fps = {},
      const flatbuffers::Optional<double> speed = {},
      const flatbuffers::Optional<double> frameLimit = {},
      const flatbuffers::Optional<double> fpsLow = {},
      const flatbuffers::Optional<double> displayedFps = {}
    )
    {
      const auto sampleWaitsFor = buffer_.CreateString("now");
      wire::NetSampleBuilder netSample(buffer_);
      netSample.add_wait(wait);
      netSample.add_waits_for(sampleWaitsFor);
      const auto last = netSample.Finish();
      const auto netWaitsFor = buffer_.CreateString("now");
      const auto columns = buffer_.CreateVector(std::vector<flatbuffers::Offset<wire::NetColumn>>{});
      wire::NetReadingBuilder net(buffer_);
      net.add_columns(columns);
      net.add_waits_for(netWaitsFor);
      net.add_last(last);
      const auto netReading = net.Finish();
      const auto renderer = buffer_.CreateString("test-renderer");
      const auto ticks = buffer_.CreateVectorOfStructs<wire::Tick>(0, [](std::size_t, auto*) {});
      const auto players = buffer_.CreateVector(std::vector<flatbuffers::Offset<wire::Player>>{});
      const auto kinds = buffer_.CreateVector(std::vector<flatbuffers::Offset<wire::ProcessorKind>>{});
      wire::SceneBuilder scene(buffer_);
      scene.add_renderer(renderer);
      scene.add_ticks(ticks);
      scene.add_players(players);
      scene.add_net(netReading);
      scene.add_kinds(kinds);
      const auto sceneReading = scene.Finish();
      const auto processors = buffer_.CreateVectorOfStructs<wire::SeriesValue>(0, [](std::size_t, auto*) {});
      const auto longest = buffer_.CreateVectorOfStructs<wire::SeriesValue>(0, [](std::size_t, auto*) {});
      const auto speeds = buffer_.CreateVectorOfStructs<wire::SeriesValue>(0, [](std::size_t, auto*) {});
      const auto position = wire::CreatePosition(
        buffer_,
        0,
        flatbuffers::Optional<std::uint64_t>{},
        flatbuffers::Optional<std::uint64_t>{},
        flatbuffers::Optional<std::int32_t>(gameTick),
        flatbuffers::Optional<std::uint32_t>{},
        flatbuffers::Offset<wire::ReplayReference>{},
        flatbuffers::Optional<std::int32_t>{},
        false
      );
      wire::ReadingBuilder reading(buffer_);
      if (frameMs) {
        reading.add_frame_ms(*frameMs);
      }
      if (fps) {
        reading.add_fps(*fps);
      } else {
        reading.add_fps_cause(wire::Cause::NoFrameInLastSecond);
      }
      if (fpsLow) {
        reading.add_fps_low(*fpsLow);
      } else {
        reading.add_fps_low_cause(wire::Cause::FewerFramesThanRule);
      }
      if (displayedFps) {
        reading.add_displayed_fps(*displayedFps);
      } else {
        reading.add_displayed_fps_cause(wire::Cause::DisplayDoesNotTell);
      }
      if (speed) {
        reading.add_speed(*speed);
      }
      if (frameLimit) {
        reading.add_frame_limit(*frameLimit);
      } else {
        reading.add_frame_limit_cause(wire::Cause::NoFrameLimit);
      }
      reading.add_limit(limit);
      reading.add_processors(processors);
      reading.add_longest(longest);
      reading.add_speeds(speeds);
      reading.add_scene(sceneReading);
      const auto metrics = reading.Finish();
      AppendFrame(wire::RecordBody::Sample, wire::CreateSample(buffer_, sequence, position, metrics).Union());
    }

    void AppendEnd(
      const std::uint64_t sequence
    )
    {
      AppendFrame(wire::RecordBody::End, wire::CreateEnd(buffer_, sequence, true).Union());
    }

    const std::string& Bytes() const
    {
      return bytes_;
    }

  private:
    void AppendFrame(
      const wire::RecordBody kind,
      const flatbuffers::Offset<void> body
    )
    {
      wire::FinishSizePrefixedRecordBuffer(buffer_, wire::CreateRecord(buffer_, kind, body));
      const auto digest = wire::DigestOfFrameBytes({buffer_.GetBufferPointer(), buffer_.GetSize()});
      bytes_.append(reinterpret_cast<const char*>(buffer_.GetBufferPointer()), buffer_.GetSize());
      bytes_.append(reinterpret_cast<const char*>(digest.data()), digest.size());
      buffer_.Clear();
    }

    flatbuffers::FlatBufferBuilder buffer_{1024};
    std::string bytes_;
  };

  void AppendedEnumValuesDecodeAsNumbers()
  {
    TypedRecordingBytes recording;
    recording.AppendSample(1, 100, wire::Limit::Cpu, wire::Wait::Data);
    recording.AppendSample(2, 100, static_cast<wire::Limit>(5), static_cast<wire::Wait>(4));
    recording.AppendSample(3, 100, wire::Limit::Cpu, wire::Wait::Data);
    const auto result = Read(recording.Bytes(), {.limit = 20});
    Check(
      result.records.find("\"wait\":\"data\"") != std::string::npos &&
        result.records.find("\"limit\":\"cpu\"") != std::string::npos,
      "known enum values keep their words"
    );
    Check(
      result.records.find("\"wait\":4") != std::string::npos &&
        result.records.find("\"limit\":5") != std::string::npos &&
        result.records.find("\"wait\":\"4\"") == std::string::npos &&
        result.records.find("\"limit\":\"5\"") == std::string::npos,
      "appended enum values decode as their numbers, never as known words"
    );
    Check(Count(result.summary, "samples") == 3, "the frame after an appended value still decodes");
  }

  void LowPeaksKeepMeasuredZeroWhileAbsentStaysUnavailable()
  {
    constexpr auto position = R"({"session":5,"gameTick":100})";
    const std::string legacy = std::string(kHeader) +
      Sample(1,
             position,
             {},
             R"({"fps":0,"fpsLow":0,"displayedFps":0,"speedRatio":0,"frameLimitFps":null,"frameMs":10})") +
      Sample(2,
             position,
             {},
             R"({"fps":30,"fpsLow":20,"displayedFps":25,"speedRatio":0.5,"frameLimitFps":60,"frameMs":10})") +
      Sample(3,
             position,
             {},
             R"({"fps":null,"fpsLow":null,"displayedFps":null,"speedRatio":0.25,"frameLimitFps":120,"frameMs":10})") +
      Sample(4, position, {}, R"({"frameMs":10})");
    const auto inspected = Read(legacy, {.peakCount = 3});
    const auto& fps = PeakMetric(inspected.summary, "lowestFps");
    const auto& fpsRows = Field(fps, "rows").items;
    const auto& speed = PeakMetric(inspected.summary, "lowestSpeed");
    const auto& speedRows = Field(speed, "rows").items;
    const auto& onePercent = PeakMetric(inspected.summary, "lowestOnePercentFps");
    const auto& displayed = PeakMetric(inspected.summary, "lowestDisplayedFps");
    const auto& limit = PeakMetric(inspected.summary, "lowestConfiguredFpsLimit");
    const auto& limitRows = Field(limit, "rows").items;
    const auto& frame = PeakMetric(inspected.summary, "averageDuration");
    Check(
      Count(fps, "readings") == 2 && Count(fps, "unavailable") == 2 && fpsRows.size() == 2 &&
        NumberEquals(fpsRows[0], "value", 0.0) && Count(fpsRows[0], "sequence") == 1 &&
        Count(fpsRows[1], "value") == 30 && Count(speed, "readings") == 3 && Count(speed, "unavailable") == 1 &&
        speedRows.size() == 3 && NumberEquals(speedRows[0], "value", 0.0) && speedRows[1].Number("value") == 0.25 &&
        speedRows[2].Number("value") == 0.5 && Count(onePercent, "readings") == 2 &&
        Count(onePercent, "unavailable") == 2 && NumberEquals(Field(onePercent, "rows").items[0], "value", 0.0) &&
        Count(displayed, "readings") == 2 && Count(displayed, "unavailable") == 2 &&
        NumberEquals(Field(displayed, "rows").items[0], "value", 0.0) && Count(limit, "readings") == 2 &&
        Count(limit, "unavailable") == 2 && limitRows.size() == 2 && Count(limitRows[0], "value") == 60 &&
        Count(limitRows[1], "value") == 120 && Count(frame, "readings") == 4 && Count(frame, "unavailable") == 0 &&
        Field(frame, "rows").items.size() == 3,
      "legacy peaks keep a measured zero and report missing or null low metrics as unavailable"
    );

    TypedRecordingBytes recording;
    recording.AppendSample(1, 100, wire::Limit::Cpu, wire::Wait::Data, 10.0, 0.0, 0.0, {}, 0.0, 0.0);
    recording.AppendSample(2, 101, wire::Limit::FrameLimit, wire::Wait::Data, 10.0, 30.0, 0.75, 60.0, 20.0, 25.0);
    recording.AppendSample(3, 102, wire::Limit::Cpu, wire::Wait::Data, 10.0, flatbuffers::Optional<double>{}, 0.5);
    const auto typed = Read(recording.Bytes(), {.limit = 20, .peakCount = 3});
    const auto& typedFps = PeakMetric(typed.summary, "lowestFps");
    const auto& typedFpsRows = Field(typedFps, "rows").items;
    const auto& typedSpeed = PeakMetric(typed.summary, "lowestSpeed");
    const auto& typedSpeedRows = Field(typedSpeed, "rows").items;
    const auto& typedOnePercent = PeakMetric(typed.summary, "lowestOnePercentFps");
    const auto& typedDisplayed = PeakMetric(typed.summary, "lowestDisplayedFps");
    const auto& typedLimit = PeakMetric(typed.summary, "lowestConfiguredFpsLimit");
    const auto& typedFrame = PeakMetric(typed.summary, "averageDuration");
    Check(
      Count(typedFps, "readings") == 2 && Count(typedFps, "unavailable") == 1 && typedFpsRows.size() == 2 &&
        NumberEquals(typedFpsRows[0], "value", 0.0) && Count(typedFpsRows[1], "value") == 30 &&
        Count(typedSpeed, "readings") == 3 && Count(typedSpeed, "unavailable") == 0 && typedSpeedRows.size() == 3 &&
        NumberEquals(typedSpeedRows[0], "value", 0.0) && typedSpeedRows[1].Number("value") == 0.5 &&
        typedSpeedRows[2].Number("value") == 0.75 && Count(typedOnePercent, "readings") == 2 &&
        Count(typedOnePercent, "unavailable") == 1 &&
        NumberEquals(Field(typedOnePercent, "rows").items[0], "value", 0.0) &&
        Count(Field(typedOnePercent, "rows").items[1], "value") == 20 && Count(typedDisplayed, "readings") == 2 &&
        Count(typedDisplayed, "unavailable") == 1 &&
        NumberEquals(Field(typedDisplayed, "rows").items[0], "value", 0.0) &&
        Count(Field(typedDisplayed, "rows").items[1], "value") == 25 && Count(typedLimit, "readings") == 1 &&
        Count(typedLimit, "unavailable") == 2 && Count(Field(typedLimit, "rows").items[0], "value") == 60 &&
        Count(typedFrame, "readings") == 3 && Count(typedFrame, "unavailable") == 0,
      "typed peaks keep a present zero and report an absent value or no configured limit as unavailable"
    );
    std::vector<JsonNode> decoded;
    {
      std::istringstream lines(typed.records);
      std::string line;
      while (std::getline(lines, line)) {
        if (!line.empty()) {
          auto parsed = scfa::online::ParseJson(line);
          Check(parsed.has_value(), "every typed record line is valid JSON");
          decoded.push_back(std::move(*parsed));
        }
      }
    }
    const JsonNode* zeroSample = nullptr;
    const JsonNode* absentSample = nullptr;
    for (const auto& record : decoded) {
      if (record.String("type") == "sample" && record.String("sequence") == "1") {
        zeroSample = &record;
      } else if (record.String("type") == "sample" && record.String("sequence") == "3") {
        absentSample = &record;
      }
    }
    Check(
      zeroSample != nullptr && absentSample != nullptr,
      "typed decode keeps a genuine zero as a number and names the cause of an absent fps, fps low or displayed fps"
    );
    const auto& zeroMetrics = Field(Field(*zeroSample, "raw"), "metrics");
    const auto& zeroUnavailable = Field(Field(*zeroSample, "raw"), "unavailable");
    const auto& absentMetrics = Field(Field(*absentSample, "raw"), "metrics");
    const auto& absentUnavailable = Field(Field(*absentSample, "raw"), "unavailable");
    Check(
      NumberEquals(zeroMetrics, "fps", 0.0) && NumberEquals(zeroMetrics, "fpsLow", 0.0) &&
        NumberEquals(zeroMetrics, "displayedFps", 0.0) && zeroUnavailable.Get("fps") == nullptr &&
        zeroUnavailable.Get("fpsLow") == nullptr && zeroUnavailable.Get("displayedFps") == nullptr &&
        Field(absentMetrics, "fps").kind == Kind::Null && Field(absentMetrics, "fpsLow").kind == Kind::Null &&
        Field(absentMetrics, "displayedFps").kind == Kind::Null &&
        absentUnavailable.String("fps") == "NoFrameInLastSecond" &&
        absentUnavailable.String("fpsLow") == "FewerFramesThanRule" &&
        absentUnavailable.String("displayedFps") == "DisplayDoesNotTell",
      "typed decode keeps a genuine zero as a number and names the cause of an absent fps, fps low or displayed fps"
    );
  }

  /**
   * Writes the typed recordings that CliTests.cmake gives to the program of `scfa telemetry` into `folder`: a whole
   * one, one with a wrong byte in its second sample, and one whose game ended while it wrote that sample.
   */
  void WriteRecordings(
    const std::filesystem::path& folder
  )
  {
    TypedRecordingBytes recording;
    recording.AppendSample(1, 15, wire::Limit::Cpu, wire::Wait::Data, 22.5);
    const auto second = recording.Bytes().size();
    recording.AppendSample(2, 16, wire::Limit::Cpu, wire::Wait::Data, 30.5);
    const auto end = recording.Bytes().size();
    recording.AppendEnd(2);
    auto damaged = recording.Bytes();
    damaged[second + (end - second) / 2] ^= 1;
    const auto write = [&](const char* name, const std::string_view bytes) {
      std::ofstream file(folder / name, std::ios::binary);
      file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
      Check(static_cast<bool>(file.flush()), "the recording is written");
    };
    write("whole.scfaperf", recording.Bytes());
    write("damaged.scfaperf", damaged);
    write("cut.scfaperf", std::string_view(recording.Bytes()).substr(0, end - 1));
  }
} // namespace

int main(
  const int argc,
  const char* const* const argv
)
{
  constexpr std::array tests = {
    FiltersPreserveSequenceAndReplayContext,
    ExactInputIdentityInWindowAndFrameTraces,
    FirstQueueUsesTheFramesPositionAndReportsUnavailableEnds,
    ReplayBatchCanContainAnEarlierSeekEpoch,
    MenuFramesAreDistinctFromTheFirstGameTick,
    ALaterQueueCompletesEvidenceWithMissingEndpoints,
    AccountsForAcquisitionsWithoutARecordedFrame,
    SummarizesHandlerAndCameraCheckpoints,
    SeparatesDoubleClickSearchFromSelectionCommit,
    RecoversOnlyCompleteLines,
    TraceOnlyBeatsKeepInputEvidenceWithoutAddingMissingMetricReadings,
    PeaksRankTheFirstQueueAndUseOriginalFrameAndSamplePositions,
    CameraChangesCarryThroughFiltersAndGroupStableZoomWindows,
    CameraGroupingRejectsUncoveredRevisionsAndMixedSeekEpochs,
    AppendedEnumValuesDecodeAsNumbers,
    LowPeaksKeepMeasuredZeroWhileAbsentStaysUnavailable,
    CompanionSiblingIsObservedBesideTheRecording,
  };
  try {
    if (argc == 3 && std::string_view(argv[1]) == "--write-recordings") {
      WriteRecordings(argv[2]);
      return 0;
    }
    for (const auto test : tests) {
      test();
    }
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
  return 0;
}
