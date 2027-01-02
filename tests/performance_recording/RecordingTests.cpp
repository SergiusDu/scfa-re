// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#if defined(__linux__)
#define _GNU_SOURCE 1
#endif

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <random>
#include <source_location>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#if defined(__linux__) || defined(__APPLE__)
#include <stdio.h>
#endif

#include "PerformanceRecording_generated.h"

#include "adapters/file/Recording.h"
#include "adapters/file/TypedFileRead.h"
#include "adapters/file/TypedFrameInput.h"
#include "core/JsonFields.h"
#include "platform/OpenFile.h"
#include "moho/telemetry/format/layout/PerformanceRecordingFrameExtentAndDigest.h"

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

  /** A borrowed binary scratch file holding one recording's bytes, rewound for reading and gone on close. */
  class ScratchFile
  {
  public:
    explicit ScratchFile(
      const std::string& bytes
    )
      : mFile(std::tmpfile())
    {
      Check(mFile != nullptr, "scratch recording file is created");
      if (!bytes.empty()) {
        Check(std::fwrite(bytes.data(), 1, bytes.size(), mFile) == bytes.size(), "scratch recording is written");
      }
      std::rewind(mFile);
    }

    ScratchFile(const ScratchFile&) = delete;
    ScratchFile& operator=(const ScratchFile&) = delete;

    ~ScratchFile()
    {
      if (mFile != nullptr) {
        std::fclose(mFile);
      }
    }

    [[nodiscard]] std::FILE* Get() const
    {
      return mFile;
    }

  private:
    std::FILE* mFile;
  };

#if defined(__linux__) || defined(__APPLE__)
  /** A borrowed in-memory file that serves the given bytes and then fails its reading instead of ending cleanly. */
  class FailingAfterBytesFile
  {
  public:
    explicit FailingAfterBytesFile(
      const std::string& bytes
    )
      : mState{bytes.data(), bytes.size(), 0}
    {
#if defined(__linux__)
      cookie_io_functions_t io{};
      io.read = &ReadBytes;
      io.close = &CloseBytes;
      mFile = ::fopencookie(&mState, "rb", io);
#else
      mFile = ::funopen(&mState, &ReadBytes, nullptr, nullptr, &CloseBytes);
#endif
      Check(mFile != nullptr, "the failing in-memory recording file is created");
    }

    FailingAfterBytesFile(const FailingAfterBytesFile&) = delete;
    FailingAfterBytesFile& operator=(const FailingAfterBytesFile&) = delete;

    ~FailingAfterBytesFile()
    {
      if (mFile != nullptr) {
        std::fclose(mFile);
      }
    }

    [[nodiscard]] std::FILE* Get() const
    {
      return mFile;
    }

  private:
    struct State
    {
      const char* data;
      std::size_t size;
      std::size_t at = 0;
    };

#if defined(__linux__)
    static ssize_t ReadBytes(
      void* cookie,
      char* buffer,
      std::size_t count
    )
    {
      auto* state = static_cast<State*>(cookie);
      if (state->at >= state->size) {
        return -1;
      }
      const auto copied = std::min(count, state->size - state->at);
      std::memcpy(buffer, state->data + state->at, copied);
      state->at += copied;
      return static_cast<ssize_t>(copied);
    }
#else
    static int ReadBytes(
      void* cookie,
      char* buffer,
      const int count
    )
    {
      auto* state = static_cast<State*>(cookie);
      if (state->at >= state->size || count <= 0) {
        return -1;
      }
      const auto wanted = static_cast<std::size_t>(count);
      const auto copied = std::min(wanted, state->size - state->at);
      std::memcpy(buffer, state->data + state->at, copied);
      state->at += copied;
      return static_cast<int>(copied);
    }
#endif

    static int CloseBytes(
      void*
    )
    {
      return 0;
    }

    State mState;
    std::FILE* mFile = nullptr;
  };
#endif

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
    ScratchFile input(recording);
    std::ostringstream output;
    Inspect(input.Get(), output, selection, folder);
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

  struct DamagedResult
  {
    Result result;
    std::string error;
  };

  DamagedResult ReadDamaged(
    const std::string& recording,
    const std::string_view why,
    const Selection& selection = {}
  )
  {
    ScratchFile input(recording);
    std::ostringstream output;
    std::string error;
    try {
      Inspect(input.Get(), output, selection);
    } catch (const std::runtime_error& caught) {
      error = caught.what();
    }
    Check(!error.empty() && std::string_view(error).find(why) != std::string_view::npos, error);
    auto result = output.str();
    Check(result.size() >= 2 && result.back() == '\n', "damaged recording ends with its summary");
    const auto summaryStart = result.rfind('\n', result.size() - 2);
    const auto offset = summaryStart == std::string::npos ? 0 : summaryStart + 1;
    auto summary = scfa::online::ParseJson(result.substr(offset));
    Check(summary.has_value(), "the inspector emits a valid JSON summary");
    result.resize(offset);
    return {{std::move(*summary), std::move(result)}, std::move(error)};
  }

  void RequirePrefixFactsRetained(
    const JsonNode& damagedSummary,
    const JsonNode& prefixSummary,
    const std::string_view description
  )
  {
    const auto project = [](JsonNode summary) {
      for (const auto* const name : {"status", "damagedLine", "damage"}) {
        bool found = false;
        for (auto& member : summary.members) {
          if (member.first == name) {
            member.second = JsonNode{};
            found = true;
          }
        }
        Check(found, std::string("summary carries ") + name);
      }
      return summary;
    };
    const auto retained = scfa::online::ToJson(project(damagedSummary));
    const auto prefix = scfa::online::ToJson(project(prefixSummary));
    Check(
      retained == prefix,
      std::string(description) + "\nretained summary: " + retained + "\npure prefix summary: " + prefix
    );
  }

  DamagedResult ReadDamagedFromPrefix(
    const std::string& prefixRecording,
    const std::string& recording,
    const std::string_view why,
    const std::string_view description,
    const Selection& selection = {}
  )
  {
    auto damaged = ReadDamaged(recording, why, selection);
    RequirePrefixFactsRetained(damaged.result.summary, Read(prefixRecording, selection).summary, description);
    return damaged;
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

  const JsonNode& PeakMetric(const JsonNode& summary, std::string_view stage);

  void RecoversOnlyCompleteLines()
  {
    const auto prefix = std::string(kHeader) + Sample(1, R"({"gameTick":9})");
    const auto interrupted = Read(prefix);
    Check(interrupted.summary.String("status") == "interrupted", "unclosed flushed prefix is readable");
    Check(
      Field(interrupted.summary, "damagedLine").kind == Kind::Null && interrupted.summary.String("damage").empty(),
      "an interrupted recording is not damaged"
    );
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

    const auto recovered = ReadDamagedFromPrefix(
      prefix,
      prefix + "{broken}\n" + Sample(2, R"({"gameTick":10})") + "{\"type\":\"end\",\"sequence\":\"3\"}\n",
      "line 3:",
      "broken complete line",
      {.limit = 20}
    );
    Check(recovered.result.records == prefix, "only the valid prefix is emitted");
    Check(
      recovered.result.summary.String("status") == "damaged" && Count(recovered.result.summary, "damagedLine") == 3 &&
        !recovered.result.summary.String("damage").empty() && Count(recovered.result.summary, "samples") == 1 &&
        Count(recovered.result.summary, "metricSamples") == 1 && Count(recovered.result.summary, "lastSequence") == 1 &&
        Count(recovered.result.summary, "matched") == 1 && Count(recovered.result.summary, "emitted") == 1 &&
        Count(Field(recovered.result.summary, "firstMatchedPosition"), "gameTick") == 9,
      "the valid prefix and its counts survive a damaged complete line"
    );

    const auto nested = ReadDamagedFromPrefix(
      prefix,
      prefix +
        Sample(
          2,
          R"({"gameTick":10})",
          Trace(
            R"({"renderTick":10,"status":"queued","composedNs":40,"queuedNs":45,"effects":[{"id":"7","sourceNs":10}]},)"
            R"({"renderTick":10,"status":"bogus","effects":[{"id":"8"}]})"
          )
        ),
      "invalid present result for renderTick 10",
      "nested trace",
      {.limit = 20, .frameStages = true}
    );
    Check(
      nested.result.records == prefix && Count(nested.result.summary, "samples") == 1 &&
        Count(nested.result.summary, "damagedLine") == 3,
      "a refused nested trace leaves the saved prefix"
    );
    const auto& nestedStages = Field(nested.result.summary, "inputFrameStages");
    Check(
      Count(nestedStages, "firstQueuedEvents") == 0 && Field(nestedStages, "presentResults").Get("queued") == nullptr,
      "the damaged record's first frame is not counted"
    );

    const auto refusedInput = ReadDamagedFromPrefix(
      prefix,
      prefix + Sample(2, R"({"gameTick":10})", Trace(R"({"renderTick":10,"status":"queued","effects":[{"id":"x"}]})")),
      "input event ID",
      "refused input trace",
      {.inputId = 7, .limit = 20}
    );
    Check(
      Count(refusedInput.result.summary, "samples") == 1 && Count(refusedInput.result.summary, "matched") == 0 &&
        Count(refusedInput.result.summary, "damagedLine") == 3,
      "a refused input trace is not a saved sample"
    );

    const auto refusedMetric = ReadDamagedFromPrefix(
      prefix,
      prefix + Sample(2, R"({"gameTick":10})", {}, R"({"frameMs":"fast"})"),
      "invalid numeric metric averageDuration",
      "refused metric",
      {.limit = 20, .peakCount = 1}
    );
    Check(
      Count(refusedMetric.result.summary, "samples") == 1 &&
        Count(PeakMetric(refusedMetric.result.summary, "coresInUse"), "readings") == 1 &&
        Count(PeakMetric(refusedMetric.result.summary, "coresInUse"), "unavailable") == 0,
      "a refused metric sample adds no peak reading"
    );

    const auto afterEnd = ReadDamagedFromPrefix(
      prefix,
      prefix + "{\"type\":\"end\",\"sequence\":\"1\"}\n" + Sample(2, R"({"gameTick":10})"),
      "follows the terminal",
      "record after end",
      {.limit = 20}
    );
    Check(
      afterEnd.result.summary.String("status") == "damaged" && Count(afterEnd.result.summary, "damagedLine") == 4 &&
        Count(afterEnd.result.summary, "samples") == 1 && afterEnd.result.records == prefix,
      "a record after End is damage, not a completion"
    );

    const auto brokenAfterEnd = ReadDamagedFromPrefix(
      prefix, prefix + "{\"type\":\"end\",\"sequence\":\"1\"}\n{broken}\n", "line 4:", "broken after end", {.limit = 20}
    );
    Check(
      brokenAfterEnd.result.summary.String("status") == "damaged" &&
        Count(brokenAfterEnd.result.summary, "samples") == 1,
      "damage after End does not read as complete"
    );

    {
      ScratchFile input("{\"type\":\"session\",\"format\":2,\"metadata\":{}}\n");
      std::ostringstream output;
      std::string refusal;
      try {
        Inspect(input.Get(), output, {});
      } catch (const std::runtime_error& error) {
        refusal = error.what();
      }
      Check(
        refusal.find("unsupported recording format") != std::string::npos && output.str().empty(),
        "an unsupported header is refused without a summary"
      );
    }
    {
      // Whatever its number, bytes ending without a line end are a cut tail, not damage.
      const auto oversizedTail = Read(prefix + std::string(16'777'217, ' '));
      Check(
        oversizedTail.summary.String("status") == "partial-tail" && Count(oversizedTail.summary, "samples") == 1,
        "an oversized unterminated line is a partial tail"
      );
    }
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
  void DamagedRecordRollsBackOnlyItsOwnFacts()
  {
    constexpr auto position = R"({"gameTick":10})";
    {
      const auto queued = Trace(
        R"({"renderTick":10,"status":"queued","composedNs":40,"queuedNs":45,"effects":[{"id":"1","sourceNs":10,"pollNs":20,"deliveredNs":30}]})"
      );
      const auto damaged = Trace(
        R"({"renderTick":10,"status":"queued","composedNs":50,"queuedNs":60,"effects":[{"id":"2","sourceNs":10,"pollNs":20,"deliveredNs":30}]},)"
        R"({"renderTick":10,"status":"bogus","effects":[{"id":"3"}]})"
      );
      const auto prefixRecording = std::string(kHeader) + Sample(1, position, queued);
      const auto stream = prefixRecording + Sample(2, position, damaged);
      const auto result = ReadDamagedFromPrefix(
        prefixRecording, stream, "invalid present result for renderTick 10", "queued frame", {.frameStages = true}
      );
      const auto& stages = Field(result.result.summary, "inputFrameStages");
      Check(
        Count(result.result.summary, "samples") == 1 && Count(stages, "firstQueuedEvents") == 1 &&
          Count(Field(stages, "presentResults"), "queued") == 1 &&
          Count(Field(Field(stages, "stages"), "sourceToQueue"), "samples") == 1 &&
          Count(Field(Field(stages, "stages"), "sourceToQueue"), "maxNs") == 35,
        "a queued event, its durations and its present count from the damaged record are rolled back"
      );
    }
    {
      const auto skipped = Trace(R"({"renderTick":10,"status":"skipped","effects":[{"id":"8"}]})");
      const auto damaged = Trace(
        R"({"renderTick":10,"status":"queued","composedNs":35,"queuedNs":40,"effects":[{"id":"8","sourceNs":10,"pollNs":12,"deliveredNs":15}]},)"
        R"({"renderTick":10,"status":"bogus","effects":[{"id":"9"}]})"
      );
      const auto prefixRecording = std::string(kHeader) + Sample(1, position, skipped);
      const auto stream = prefixRecording + Sample(2, position, damaged);
      const auto result = ReadDamagedFromPrefix(
        prefixRecording, stream, "invalid present result for renderTick 10", "evidence flip", {.frameStages = true}
      );
      const auto& stages = Field(result.result.summary, "inputFrameStages");
      Check(
        Count(result.result.summary, "samples") == 1 && Count(stages, "eventsWithoutRecordedQueue") == 1 &&
          Count(stages, "firstQueuedEvents") == 0 && Count(Field(stages, "presentResults"), "skipped") == 1 &&
          Field(stages, "presentResults").Get("queued") == nullptr,
        "a queue evidence flip from the damaged record is rolled back"
      );
    }
    {
      const auto queued = Trace(
        R"({"renderTick":10,"status":"queued","composedNs":40,"queuedNs":45,"effects":[{"id":"1","sourceNs":10,"pollNs":20,"deliveredNs":30}]})"
      );
      const auto damaged = Trace(
        R"({"renderTick":10,"status":"queued","effects":[{"id":"1"}]},)"
        R"({"renderTick":10,"status":"bogus","effects":[{"id":"2"}]})"
      );
      const auto prefixRecording = std::string(kHeader) + Sample(1, position, queued);
      const auto stream = prefixRecording + Sample(2, position, damaged);
      const auto result = ReadDamagedFromPrefix(
        prefixRecording, stream, "invalid present result for renderTick 10", "repeated queue", {.frameStages = true}
      );
      const auto& stages = Field(result.result.summary, "inputFrameStages");
      Check(
        Count(stages, "firstQueuedEvents") == 1 && Count(stages, "repeatedQueuedEffects") == 0,
        "a repeated queue from the damaged record is rolled back"
      );
    }
    {
      const auto acquisitions =
        Sample(1, position, R"(,"inputWindowTrace":{"receipts":[{"id":"1","stage":"acquired"}]})");
      const auto damaged = Trace(
        R"({"renderTick":10,"status":"queued","composedNs":40,"queuedNs":45,"effects":[{"id":"1","sourceNs":10,"pollNs":20,"deliveredNs":30}]},)"
        R"({"renderTick":10,"status":"bogus","effects":[{"id":"2"}]})"
      );
      const auto prefixRecording = std::string(kHeader) + acquisitions;
      const auto stream = prefixRecording + Sample(2, position, damaged);
      const auto result = ReadDamagedFromPrefix(
        prefixRecording, stream, "invalid present result for renderTick 10", "frame event", {.frameStages = true}
      );
      const auto& stages = Field(result.result.summary, "inputFrameStages");
      Check(
        Count(stages, "acquiredEvents") == 1 && Count(stages, "acquiredWithoutRecordedFrame") == 1 &&
          Count(stages, "firstQueuedEvents") == 0,
        "a recorded frame event from the damaged record leaves the acquisition unmatched"
      );
    }
    {
      const auto prefixWindow = Sample(
        1,
        position,
        R"(,"inputWindowTrace":{"receipts":[)"
        R"({"id":"17","stage":"wheelHandlerEntered","deliveredNs":100,"checkpointNs":103},)"
        R"({"id":"17","stage":"shellHandlerAccepted","eventKind":"wheel","deliveredNs":100,"checkpointNs":145}],)"
        R"("capacityUnavailable":1})"
      );
      const auto damagedWindow = Sample(
        2,
        position,
        R"(,"inputWindowTrace":{"receipts":[)"
        R"({"id":"2","stage":"acquired"},)"
        R"({"id":"17","stage":"wheelCursorReady","deliveredNs":100,"checkpointNs":127},)"
        R"({"id":"18","stage":"shellHandlerDeclined","eventKind":"keyDown","deliveredNs":200,"checkpointNs":213},)"
        R"({"id":"17","stage":"wheelCursorReady","deliveredNs":100,"checkpointNs":128}],)"
        R"("capacityUnavailable":4})"
      );
      const auto prefixRecording = std::string(kHeader) + prefixWindow;
      const auto stream = prefixRecording + damagedWindow;
      const auto result = ReadDamagedFromPrefix(
        prefixRecording, stream, "duplicate wheelCursorReady for input 17", "window traces", {.frameStages = true}
      );
      const auto& stages = Field(result.result.summary, "inputFrameStages");
      const auto& windowStages = Field(stages, "windowStages");
      const auto& handlers = Field(windowStages, "deliveryToHandlerReturn");
      const auto& wheel = Field(windowStages, "wheel");
      Check(
        Count(result.result.summary, "samples") == 1 && Count(stages, "acquiredEvents") == 0 &&
          Count(stages, "windowCapacityUnavailable") == 1 &&
          Count(Field(wheel, "handlerEntryToCursorReady"), "samples") == 0 &&
          Count(Field(handlers, "wheel"), "p50Ns") == 45 && handlers.Get("keyDown") == nullptr,
        "window acquisitions, checkpoints, handler durations and losses from the damaged record are rolled back"
      );
    }
    {
      const auto prefixWindow = Sample(
        1,
        position,
        R"(,"inputWindowTrace":{"receipts":[{"id":"21","stage":"doubleClickHandlerEntered","deliveredNs":100,"checkpointNs":103}]})"
      );
      const auto damagedWindow = Sample(
        2,
        position,
        R"(,"inputWindowTrace":{"receipts":[)"
        R"({"id":"21","stage":"doubleClickSelectionStarted","deliveredNs":100,"checkpointNs":120},)"
        R"({"id":"21","stage":"doubleClickSelectionStarted","deliveredNs":100,"checkpointNs":121}]})"
      );
      const auto prefixRecording = std::string(kHeader) + prefixWindow;
      const auto stream = prefixRecording + damagedWindow;
      const auto result = ReadDamagedFromPrefix(
        prefixRecording,
        stream,
        "duplicate doubleClickSelectionStarted for input 21",
        "double-click traces",
        {.frameStages = true}
      );
      const auto& stages = Field(result.result.summary, "inputFrameStages");
      const auto& doubleClick = Field(Field(stages, "windowStages"), "doubleClick");
      Check(
        Count(result.result.summary, "samples") == 1 && Count(doubleClick, "noSelectionStart") == 1 &&
          Count(Field(doubleClick, "deliveryToHandlerEntry"), "samples") == 1,
        "a double-click checkpoint from the damaged record is rolled back"
      );
    }
    {
      const auto damaged = Trace(
        R"({"renderTick":10,"status":"queued","composedNs":150,"queuedNs":200,"effects":[{"id":"5","sourceNs":100,"pollNs":110,"deliveredNs":120}]},)"
        R"({"renderTick":10,"status":"bogus","effects":[{"id":"6"}]})"
      );
      const auto prefixRecording = std::string(kHeader) + Sample(1, position);
      const auto stream = prefixRecording + Sample(2, position, damaged);
      const auto result = ReadDamagedFromPrefix(
        prefixRecording, stream, "invalid present result for renderTick 10", "first-queue peak", {.peakCount = 1}
      );
      const auto& input = PeakMetric(result.result.summary, "sourceToFirstQueued");
      Check(
        Count(result.result.summary, "samples") == 1 && Count(input, "readings") == 0 &&
          Field(input, "rows").items.empty(),
        "a first-queue peak reading from the damaged record is rolled back"
      );
    }
    {
      const auto prefixRecording = std::string(kHeader) + Sample(1, position, {}, R"({"frameMs":10,"cpuCores":4})");
      const auto stream = prefixRecording +
        Sample(2, position, {}, R"({"frameMs":99,"cpuCores":9,"scene":{"net":{"last":{"pingMs":"x"}}}})");
      const auto result = ReadDamagedFromPrefix(
        prefixRecording, stream, "invalid numeric metric sampleRtt", "late metric peaks", {.peakCount = 1}
      );
      const auto& duration = PeakMetric(result.result.summary, "averageDuration");
      const auto& cores = PeakMetric(result.result.summary, "coresInUse");
      Check(
        Count(result.result.summary, "samples") == 1 && Count(duration, "readings") == 1 &&
          Field(duration, "rows").items.size() == 1 && Field(duration, "rows").items[0].Number("value") == 10 &&
          Count(cores, "readings") == 1 && Field(cores, "rows").items[0].Number("value") == 4,
        "peak readings and rows recorded before a late invalid metric are rolled back"
      );
    }
    {
      const auto prefixRecording =
        std::string(kHeader) + Sample(1, position, {}, R"({"scene":{"ticks":[{"ageSeconds":0.5,"tickMs":90}]}})");
      const auto stream = prefixRecording +
        Sample(2, position, {}, R"({"frameMs":5,"scene":{"ticks":[{"ageSeconds":"x","tickMs":95}]}})");
      const auto result = ReadDamagedFromPrefix(
        prefixRecording, stream, "invalid numeric metric ageSeconds", "tick history", {.peakCount = 1}
      );
      Check(
        Count(result.result.summary, "samples") == 1 &&
          Count(PeakMetric(result.result.summary, "recentLongestTickDuration"), "readings") == 1 &&
          Count(PeakMetric(result.result.summary, "averageDuration"), "readings") == 0 &&
          Count(PeakMetric(result.result.summary, "coresInUse"), "unavailable") == 1,
        "a tick-history reading counted before its invalid age is rolled back"
      );
    }
    {
      const auto prefixCamera =
        R"(,"cameraTrace":{"firstRevision":1,"lastRevision":1,"changes":[{"revision":1,"distance":100,"focus":[0,1,30]}]})";
      const auto damagedCamera =
        R"(,"cameraTrace":{"firstRevision":2,"lastRevision":2,"changes":[{"revision":2,"distance":150,"focus":[0,1,30]}]})";
      const auto prefixRecording = std::string(kHeader) + Sample(1, position, prefixCamera, R"({"gpuMs":12})");
      const auto stream =
        prefixRecording + Sample(2, position, damagedCamera, R"({"gpuMs":99,"scene":{"net":{"last":{"pingMs":"x"}}}})");
      const auto result = ReadDamagedFromPrefix(
        prefixRecording,
        stream,
        "invalid numeric metric sampleRtt",
        "camera bin",
        {.peakCount = 1, .cameraBinUnits = 100}
      );
      const auto& grouped = Field(Field(result.result.summary, "peaks"), "gpuByCameraDistance");
      const auto& bins = Field(grouped, "bins").items;
      Check(
        Count(result.result.summary, "samples") == 1 && bins.size() == 1 && Count(bins[0], "windows") == 1 &&
          bins[0].Number("meanWindowGpuMs") == 12 &&
          Count(PeakMetric(result.result.summary, "averageGpuWork"), "readings") == 1,
        "a camera-distance bin updated before a late invalid metric is rolled back"
      );
    }
    {
      const auto prefix = Sample(1, R"({"gameTick":9})");
      const auto damaged = Sample(
        2,
        R"({"gameTick":10,"playingReplay":true,"replaySegment":7,"replay":{"id":"game"}})",
        std::string(R"(,"sessionContext":{"mapId":"maps/test/test.scmap"})") +
          Trace(
            R"({"renderTick":10,"status":"queued","composedNs":40,"queuedNs":45,"effects":[{"id":"7","sourceNs":10,"pollNs":20,"deliveredNs":30}]},)"
            R"({"renderTick":10,"status":"bogus","effects":[{"id":"8"}]})"
          )
      );
      const auto prefixRecording = std::string(kHeader) + prefix;
      const auto stream = prefixRecording + damaged;
      const auto result = ReadDamagedFromPrefix(
        prefixRecording,
        stream,
        "invalid present result for renderTick 10",
        "replay context",
        {.limit = 20, .frameStages = true}
      );
      const auto& summary = result.result.summary;
      Check(
        result.result.records == std::string(kHeader) + prefix && Count(summary, "samples") == 1 &&
          Count(summary, "lastSequence") == 1 && Count(summary, "replaySamples") == 0 &&
          Field(summary, "replaySegments").items.empty() && Field(summary, "replayReferences").items.empty() &&
          Field(summary, "sessionContext").kind == Kind::Null,
        "replay context and session context from the damaged record are not published"
      );
    }
    {
      const auto frames =
        R"({"renderTick":10,"status":"queued","composedNs":20,"queuedNs":45,"effects":[{"id":"5","sourceNs":10,"pollNs":20,"deliveredNs":30}]},)"
        R"({"renderTick":10,"status":"queued","composedNs":40,"queuedNs":45,"effects":[{"id":"9","sourceNs":10,"deliveredNs":30}]},)"
        R"({"renderTick":10,"status":"bogus","effects":[{"id":"6"}]})";
      const auto damaged = Trace(frames, R"(,"capacityUnavailable":4,"storageUnavailable":2)");
      const auto prefixRecording = std::string(kHeader) + Sample(1, position);
      const auto stream = prefixRecording + Sample(2, position, damaged);
      const auto result = ReadDamagedFromPrefix(
        prefixRecording, stream, "invalid present result for renderTick 10", "trace losses", {.frameStages = true}
      );
      const auto& stages = Field(result.result.summary, "inputFrameStages");
      Check(
        Count(stages, "capacityUnavailable") == 0 && Count(stages, "storageUnavailable") == 0 &&
          Count(Field(Field(stages, "stages"), "deliveryToComposition"), "reversedTimes") == 0 &&
          Count(Field(Field(stages, "stages"), "sourceToPoll"), "endTimeMissing") == 0 &&
          Count(Field(Field(stages, "stages"), "pollToDelivery"), "startTimeMissing") == 0,
        "frame trace losses and reversed or missing stage ends from the damaged record are rolled back"
      );
    }
    {
      const auto prefixRecording =
        std::string(kHeader) +
        Sample(
          1,
          position,
          Trace(
            R"({"renderTick":10,"status":"queued","composedNs":40,"queuedNs":45,"effects":[{"id":"1","sourceNs":10,"pollNs":20,"deliveredNs":30}]})"
          )
        );
      const auto stream =
        prefixRecording + Sample(2, position, {}, R"({"gpuMs":5,"scene":{"net":{"last":{"pingMs":"x"}}}})");
      const auto result = ReadDamagedFromPrefix(
        prefixRecording,
        stream,
        "invalid numeric metric sampleRtt",
        "missing trace batch",
        {.peakCount = 1, .frameStages = true}
      );
      Check(
        Count(Field(result.result.summary, "inputFrameStages"), "missingTraceBatches") == 0,
        "a missing trace batch from the damaged record is rolled back"
      );
    }
    {
      const auto prefixWindow = Sample(
        1,
        position,
        R"(,"inputWindowTrace":{"receipts":[{"id":"17","stage":"wheelHandlerEntered","deliveredNs":100,"checkpointNs":103}]})"
      );
      const auto damagedWindow = Sample(
        2,
        position,
        R"(,"inputWindowTrace":{"receipts":[)"
        R"({"id":"17","stage":"wheelCursorReady","deliveredNs":100,"checkpointNs":127},)"
        R"({"id":"17","stage":"wheelCursorReady","deliveredNs":100,"checkpointNs":128}],)"
        R"("storageUnavailable":3})"
      );
      const auto prefixRecording = std::string(kHeader) + prefixWindow;
      const auto stream = prefixRecording + damagedWindow;
      const auto result = ReadDamagedFromPrefix(
        prefixRecording, stream, "duplicate wheelCursorReady for input 17", "window storage", {.frameStages = true}
      );
      Check(
        Count(Field(result.result.summary, "inputFrameStages"), "windowStorageUnavailable") == 0,
        "a window storage loss from the damaged record is rolled back"
      );
    }
    {
      const auto frames =
        R"({"renderTick":10,"status":"queued","composedNs":80,"queuedNs":90,"effects":[{"id":"5","sourceNs":100,"pollNs":110,"deliveredNs":120}]},)"
        R"({"renderTick":10,"status":"queued","composedNs":40,"queuedNs":45,"effects":[{"id":"6","pollNs":20,"deliveredNs":30}]},)"
        R"({"renderTick":10,"status":"queued","composedNs":40,"effects":[{"id":"7","sourceNs":10,"pollNs":20,"deliveredNs":30}]},)"
        R"({"renderTick":10,"status":"bogus","effects":[{"id":"8"}]})";
      const auto prefixRecording = std::string(kHeader) + Sample(1, position);
      const auto stream = prefixRecording + Sample(2, position, Trace(frames));
      const auto result = ReadDamagedFromPrefix(
        prefixRecording, stream, "invalid present result for renderTick 10", "input peak counters", {.peakCount = 1}
      );
      const auto& input = PeakMetric(result.result.summary, "sourceToFirstQueued");
      Check(
        Count(input, "readings") == 0 && Count(input, "unavailable") == 0 && Count(input, "reversedTimes") == 0 &&
          Count(input, "missingSource") == 0 && Count(input, "missingQueue") == 0,
        "reversed and missing-endpoint input readings from the damaged record are rolled back"
      );
    }
    {
      const auto prefixCamera =
        R"(,"cameraTrace":{"firstRevision":1,"lastRevision":1,"changes":[{"revision":1,"distance":100,"focus":[0,1,30]}]})";
      const auto prefixRecording = std::string(kHeader) + Sample(1, position, prefixCamera, R"({"gpuMs":12})");
      const auto stream =
        prefixRecording + Sample(2, position, {}, R"({"gpuMs":99,"scene":{"net":{"last":{"pingMs":"x"}}}})");
      const auto result = ReadDamagedFromPrefix(
        prefixRecording,
        stream,
        "invalid numeric metric sampleRtt",
        "camera-less bin window",
        {.peakCount = 1, .cameraBinUnits = 100}
      );
      const auto& grouped = Field(Field(result.result.summary, "peaks"), "gpuByCameraDistance");
      const auto& bins = Field(grouped, "bins").items;
      Check(
        Count(grouped, "unavailableWindows") == 0 && Count(grouped, "mixedWindows") == 0 &&
          Count(grouped, "unbinnedWindows") == 0 && bins.size() == 1 && Count(bins[0], "windows") == 1 &&
          bins[0].Number("meanWindowGpuMs") == 12,
        "a camera-less GPU window from the damaged record is rolled back"
      );
    }
    {
      const auto prefixCamera =
        R"(,"cameraTrace":{"firstRevision":1,"lastRevision":1,"changes":[{"revision":1,"distance":100,"focus":[0,1,30]}]})";
      const auto damagedCamera =
        R"(,"cameraTrace":{"firstRevision":1,"lastRevision":2,"changes":[{"revision":2,"distance":220}]})";
      const auto prefixRecording = std::string(kHeader) + Sample(1, position, prefixCamera, R"({"gpuMs":12})");
      const auto stream =
        prefixRecording + Sample(2, position, damagedCamera, R"({"gpuMs":99,"scene":{"net":{"last":{"pingMs":"x"}}}})");
      const auto result = ReadDamagedFromPrefix(
        prefixRecording,
        stream,
        "invalid numeric metric sampleRtt",
        "mixed camera bin",
        {.peakCount = 1, .cameraBinUnits = 100}
      );
      const auto& grouped = Field(Field(result.result.summary, "peaks"), "gpuByCameraDistance");
      const auto& bins = Field(grouped, "bins").items;
      Check(
        Count(grouped, "unavailableWindows") == 0 && Count(grouped, "mixedWindows") == 0 &&
          Count(grouped, "unbinnedWindows") == 0 && bins.size() == 1 && Count(bins[0], "windows") == 1 &&
          bins[0].Number("meanWindowGpuMs") == 12,
        "a mixed-distance GPU window from the damaged record is rolled back"
      );
    }
    {
      const auto prefixCamera =
        R"(,"cameraTrace":{"firstRevision":1,"lastRevision":1,"changes":[{"revision":1,"distance":100,"focus":[0,1,30]}]})";
      const auto damagedCamera =
        R"(,"cameraTrace":{"firstRevision":2,"lastRevision":2,"changes":[{"revision":2,"distance":3e21}]})";
      const auto prefixRecording = std::string(kHeader) + Sample(1, position, prefixCamera, R"({"gpuMs":12})");
      const auto stream =
        prefixRecording + Sample(2, position, damagedCamera, R"({"gpuMs":99,"scene":{"net":{"last":{"pingMs":"x"}}}})");
      const auto result = ReadDamagedFromPrefix(
        prefixRecording,
        stream,
        "invalid numeric metric sampleRtt",
        "unbinned camera window",
        {.peakCount = 1, .cameraBinUnits = 100}
      );
      const auto& grouped = Field(Field(result.result.summary, "peaks"), "gpuByCameraDistance");
      const auto& bins = Field(grouped, "bins").items;
      Check(
        Count(grouped, "unavailableWindows") == 0 && Count(grouped, "mixedWindows") == 0 &&
          Count(grouped, "unbinnedWindows") == 0 && bins.size() == 1 && Count(bins[0], "windows") == 1 &&
          bins[0].Number("meanWindowGpuMs") == 12,
        "an unbinned GPU window from the damaged record is rolled back"
      );
    }
    {
      const auto damagedCamera =
        R"(,"cameraTrace":{"firstRevision":1,"lastRevision":1,"changes":[{"revision":1,"distance":100}]})";
      const auto prefixRecording = std::string(kHeader) + Sample(1, position);
      const auto stream =
        prefixRecording + Sample(2, position, damagedCamera, R"({"gpuMs":99,"scene":{"net":{"last":{"pingMs":"x"}}}})");
      const auto result = ReadDamagedFromPrefix(
        prefixRecording,
        stream,
        "invalid numeric metric sampleRtt",
        "new camera bin",
        {.peakCount = 1, .cameraBinUnits = 100}
      );
      const auto& grouped = Field(Field(result.result.summary, "peaks"), "gpuByCameraDistance");
      Check(
        Field(grouped, "bins").items.empty() && Count(grouped, "unavailableWindows") == 1 &&
          Count(grouped, "mixedWindows") == 0 && Count(grouped, "unbinnedWindows") == 0,
        "a camera bin created by the damaged record is rolled back"
      );
    }
  }

  void DamageKeepsHeaderAndIoDistinctions()
  {
    const auto prefix = std::string(kHeader) + Sample(1, R"({"gameTick":9})");
    RequireFailure("", "file contains no session header");
    RequireFailure("{broken}\n", "line 1:");
    {
      const auto result = ReadDamagedFromPrefix(
        prefix,
        prefix + std::string(16'777'217, ' ') + "\n" + Sample(2, R"({"gameTick":10})"),
        "record exceeds the 16 MiB record limit",
        "oversized record",
        {.limit = 20}
      );
      Check(
        result.result.records == prefix && result.result.summary.String("status") == "damaged" &&
          Count(result.result.summary, "damagedLine") == 3 && Count(result.result.summary, "samples") == 1,
        "an oversized complete line is damage after the valid prefix"
      );
    }
    {
      const auto result = ReadDamagedFromPrefix(
        prefix,
        prefix + "{\"type\":\"end\",\"sequence\":3}\n",
        "record sequence must be a decimal string",
        "terminal bad sequence",
        {.limit = 20}
      );
      Check(
        result.result.records == prefix && result.result.summary.String("status") == "damaged" &&
          Count(result.result.summary, "samples") == 1,
        "a terminal record with a bad sequence is damage"
      );
    }
    {
      // A directory opened for binary reading fails its first read on the platform
      // itself where it can be opened (POSIX); where it cannot (Windows), this case
      // does not exist and claims nothing. No portable fixture fails a read midway
      // through a recording; the transport cases prove the classification itself.
      const std::shared_ptr<std::FILE> directory(
        platform::OpenSharedFile(std::filesystem::path("."), "rb"), scfa::performance::CloseTypedFile{}
      );
      if (directory != nullptr) {
        std::ostringstream output;
        std::string refusal;
        try {
          Inspect(directory.get(), output, {.limit = 20});
        } catch (const std::runtime_error& error) {
          refusal = error.what();
        }
        Check(
          refusal.find("cannot read recording") != std::string::npos && output.str().empty(),
          "a read failure is refused without a summary"
        );
      }
    }
    {
      class FailingOutput final : public std::streambuf
      {
      protected:
        int overflow(
          const int
        ) override
        {
          return traits_type::eof();
        }
      };

      FailingOutput sink;
      std::ostream output(&sink);
      ScratchFile input(prefix + "{\"type\":\"end\",\"sequence\":\"1\"}\n");
      std::string refusal;
      try {
        Inspect(input.Get(), output, {.limit = 20});
      } catch (const std::runtime_error& error) {
        refusal = error.what();
      }
      Check(
        refusal.find("cannot write inspection output") != std::string::npos,
        "a write failure is refused as an output failure, not as record damage"
      );
    }
    {
      class FailingSyncOutput final : public std::streambuf
      {
      protected:
        int overflow(
          const int character
        ) override
        {
          return character;
        }

        int sync() override
        {
          return traits_type::eof();
        }
      };

      FailingSyncOutput sink;
      std::ostream output(&sink);
      ScratchFile input(prefix + Sample(2, R"({"gameTick":10})", {}, R"({"frameMs":"fast"})"));
      std::string refusal;
      try {
        Inspect(input.Get(), output, {.limit = 20, .peakCount = 1});
      } catch (const std::runtime_error& error) {
        refusal = error.what();
      }
      Check(
        refusal.find("cannot write inspection output") != std::string::npos &&
          refusal.find("invalid numeric metric") == std::string::npos,
        "a sync failure on the damaged summary is refused as an output failure, not as record damage"
      );
    }
  }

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
        0,
        flatbuffers::Optional<wire::MountedOutcome>{},
        flatbuffers::Optional<std::int32_t>{},
        flatbuffers::Optional<std::int32_t>{}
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
        false,
        flatbuffers::Optional<wire::SelectedBy>{},
        flatbuffers::Optional<wire::MountedOutcome>{},
        flatbuffers::Optional<std::int32_t>{},
        flatbuffers::Optional<std::int32_t>{}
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
    write("byte-after-end.scfaperf", recording.Bytes() + "X");
  }

  /**
   * The native transport tells a clean end from a failed reading at the read that
   * made them, counts the bytes that read really delivered, and never takes memory
   * or bytes on the strength of a frame's claim alone.
   */
  void TypedTransportDistinguishesEndFailureAndDeliveredBytes()
  {
    using scfa::performance::kLargestInitialTypedFrameBytes;
    using scfa::performance::ReadTypedFile;
    using scfa::performance::ReadTypedFrame;
    using scfa::performance::TypedFileReadOutcome;
    using scfa::performance::TypedFrameOutcome;

    const auto asBytes = [](const std::string& text) {
      return std::span<const std::uint8_t>(reinterpret_cast<const std::uint8_t*>(text.data()), text.size());
    };
    const auto claimBytes = [](const std::uint32_t claim) {
      return std::string{
        static_cast<char>(claim & 0xffu),
        static_cast<char>((claim >> 8u) & 0xffu),
        static_cast<char>((claim >> 16u) & 0xffu),
        static_cast<char>((claim >> 24u) & 0xffu)
      };
    };

    TypedRecordingBytes recording;
    const auto headerBytes = recording.Bytes().size();
    recording.AppendSample(1, 15, wire::Limit::Cpu, wire::Wait::Data, 22.5);
    const auto whole = recording.Bytes();
    const auto sampleBytes = whole.size() - headerBytes;

    {
      ScratchFile file(whole + "X");
      const auto header = ReadTypedFrame(file.Get(), {}, 0);
      Check(
        header.outcome == TypedFrameOutcome::Complete && header.bytesReceived == headerBytes &&
          header.nextOffset == headerBytes &&
          std::string(reinterpret_cast<const char*>(header.frame.data()), header.frame.size()) ==
            whole.substr(0, headerBytes),
        "the header frame is delivered whole at its exact count"
      );
      const auto sample = ReadTypedFrame(file.Get(), {}, header.nextOffset);
      Check(
        sample.outcome == TypedFrameOutcome::Complete && sample.bytesReceived == sampleBytes &&
          sample.nextOffset == whole.size() && sample.claimedFrameBytes == sampleBytes,
        "the sample frame ends exactly at the sentinel byte"
      );
      const auto sentinel = ReadTypedFrame(file.Get(), {}, sample.nextOffset);
      Check(
        sentinel.outcome == TypedFrameOutcome::CutFrame && sentinel.bytesReceived == 1 && sentinel.frame.empty(),
        "one byte past the last frame is a cut frame of exactly that byte"
      );
    }
    {
      ScratchFile file(whole);
      const auto header = ReadTypedFrame(file.Get(), {}, 0);
      const auto sample = ReadTypedFrame(file.Get(), {}, header.nextOffset);
      const auto after = ReadTypedFrame(file.Get(), {}, sample.nextOffset);
      Check(
        after.outcome == TypedFrameOutcome::NoFrame && after.bytesReceived == 0 && after.frame.empty(),
        "a clean end at a frame boundary is no frame, never a failed reading"
      );
    }
    {
      ScratchFile file(whole.substr(0, whole.size() - 1));
      const auto header = ReadTypedFrame(file.Get(), {}, 0);
      const auto sample = ReadTypedFrame(file.Get(), {}, header.nextOffset);
      Check(
        header.outcome == TypedFrameOutcome::Complete && sample.outcome == TypedFrameOutcome::CutFrame &&
          sample.bytesReceived == sampleBytes - 1 && sample.claimedFrameBytes == sampleBytes && sample.frame.empty(),
        "a frame cut in its digest keeps its delivered count and its claim, and no frame"
      );
    }
    {
      ScratchFile file(whole);
      Check(std::fseek(file.Get(), 3, SEEK_SET) == 0, "the supplied split stands in the file");
      const auto split = ReadTypedFrame(file.Get(), asBytes(whole).first(3), 3);
      Check(
        split.outcome == TypedFrameOutcome::Complete && split.bytesReceived == headerBytes &&
          split.claimedFrameBytes == headerBytes,
        "bytes supplied by the dispatcher and bytes read from the file make one exact frame"
      );
    }
    {
      ScratchFile tooSmall(claimBytes(7) + "abcd");
      const auto small = ReadTypedFrame(tooSmall.Get(), {}, 0);
      Check(
        small.outcome == TypedFrameOutcome::InvalidSize && small.bytesReceived == 4 && small.frame.empty() &&
          small.claimedFrameBytes == 7 + 4 + 8,
        "a claim below the smallest record is refused at the prefix alone"
      );
      ScratchFile tooLarge(claimBytes(2147483643u) + "abcd");
      const auto large = ReadTypedFrame(tooLarge.Get(), {}, 0);
      Check(
        large.outcome == TypedFrameOutcome::InvalidSize && large.bytesReceived == 4 && large.frame.empty(),
        "a claim above the largest record is refused at the prefix alone"
      );
      ScratchFile hugeClaim(claimBytes(2147483642u) + "ab");
      const auto huge = ReadTypedFrame(hugeClaim.Get(), {}, 0);
      Check(
        huge.outcome == TypedFrameOutcome::CutFrame && huge.bytesReceived == 6 &&
          huge.claimedFrameBytes == 2147483642u + 4 + 8 && huge.frame.empty(),
        "the largest claim alone takes no memory and no bytes that were not delivered"
      );
    }
    {
      ScratchFile file(whole);
      const auto span = asBytes(whole).first(kLargestInitialTypedFrameBytes + 1);
      const auto refused = ReadTypedFrame(file.Get(), span, span.size());
      Check(
        refused.outcome == TypedFrameOutcome::ReaderFailed && refused.bytesReceived == span.size() &&
          !refused.allocationFailed && refused.frame.empty(),
        "a supplied span past the dispatcher's bytes is refused in full"
      );
    }
    {
      const auto nothing = ReadTypedFrame(nullptr, {}, 0);
      Check(
        nothing.outcome == TypedFrameOutcome::ReaderFailed && nothing.bytesReceived == 0 && !nothing.allocationFailed &&
          nothing.frame.empty(),
        "a null handle with bytes still needed is a failed reading, answered without a read"
      );
      const auto prefixOnly = ReadTypedFrame(nullptr, asBytes(whole).first(4), 4);
      Check(
        prefixOnly.outcome == TypedFrameOutcome::ReaderFailed && prefixOnly.bytesReceived == 4 &&
          prefixOnly.claimedFrameBytes == headerBytes && prefixOnly.frame.empty(),
        "a null handle past a supplied valid prefix keeps the delivered count and the claim"
      );
      const auto invalidFirst = ReadTypedFrame(nullptr, asBytes(claimBytes(7)).first(4), 4);
      Check(
        invalidFirst.outcome == TypedFrameOutcome::InvalidSize && invalidFirst.bytesReceived == 4,
        "a refused claim is decided before the null handle is ever consulted"
      );
    }
    {
      // A directory read fails on the platform itself where a directory can be
      // opened for reading (POSIX); where it cannot (Windows), this case does
      // not exist and claims nothing.
      const std::shared_ptr<std::FILE> directory(
        platform::OpenSharedFile(std::filesystem::path("."), "rb"), scfa::performance::CloseTypedFile{}
      );
      if (directory != nullptr) {
        const auto failed = ReadTypedFrame(directory.get(), {}, 0);
        Check(
          failed.outcome == TypedFrameOutcome::ReaderFailed && failed.bytesReceived == 0 && !failed.allocationFailed &&
            failed.frame.empty(),
          "a genuine read failure is a failed reading, never a clean end"
        );
        const auto failedAfterPrefix = ReadTypedFrame(directory.get(), asBytes(whole).first(4), 4);
        Check(
          failedAfterPrefix.outcome == TypedFrameOutcome::ReaderFailed && failedAfterPrefix.bytesReceived == 4 &&
            failedAfterPrefix.claimedFrameBytes == headerBytes,
          "a read failure after a supplied prefix keeps exactly the supplied bytes"
        );
      }
    }
    {
      std::array<std::uint8_t, 8> destination{};
      const auto nullRead = ReadTypedFile(nullptr, destination);
      Check(
        nullRead.outcome == TypedFileReadOutcome::ReadFailed && nullRead.bytesDelivered == 0,
        "one native read through a null handle fails with no bytes claimed"
      );
      ScratchFile file("ab");
      const auto emptyRequest = ReadTypedFile(file.Get(), std::span<std::uint8_t>{});
      Check(
        emptyRequest.outcome == TypedFileReadOutcome::ReadFailed && emptyRequest.bytesDelivered == 0,
        "an empty native request is refused without evidence from the file"
      );
      const auto shortRead = ReadTypedFile(file.Get(), destination);
      Check(
        shortRead.outcome == TypedFileReadOutcome::End && shortRead.bytesDelivered == 2 && destination[0] == 'a' &&
          destination[1] == 'b',
        "the refused empty request read nothing: the first bytes still stand delivered"
      );
      const auto endedRead = ReadTypedFile(file.Get(), destination);
      Check(
        endedRead.outcome == TypedFileReadOutcome::End && endedRead.bytesDelivered == 0,
        "an already-ended handle answers a clean end with no further read"
      );
      ScratchFile exact("abcd");
      const auto fullRead = ReadTypedFile(exact.Get(), std::span<std::uint8_t>(destination).first(4));
      Check(
        fullRead.outcome == TypedFileReadOutcome::Complete && fullRead.bytesDelivered == 4,
        "a native read delivered whole is complete at its exact count"
      );
    }
  }

  /** A typed refusal keeps the verified prefix and names its own row: damage, another schema, or contradiction. */
  void TypedRefusalsReportTheVerifiedPrefix()
  {
    TypedRecordingBytes recording;
    const auto headerBytes = recording.Bytes().size();
    recording.AppendSample(1, 15, wire::Limit::Cpu, wire::Wait::Data, 22.5);
    const auto secondStart = recording.Bytes().size();
    recording.AppendSample(2, 16, wire::Limit::Cpu, wire::Wait::Data, 30.5);
    const auto endStart = recording.Bytes().size();
    recording.AppendEnd(2);
    const auto whole = recording.Bytes();
    const auto prefixBytes = whole.substr(0, secondStart);
    const auto redigest = [](std::string& frame) {
      const auto digest = wire::DigestOfFrameBytes(
        std::span<const std::uint8_t>(
          reinterpret_cast<const std::uint8_t*>(frame.data()), frame.size() - wire::kDigestBytes
        )
      );
      for (std::size_t at = 0; at < digest.size(); ++at) {
        frame[frame.size() - digest.size() + at] = static_cast<char>(digest[at]);
      }
    };
    const auto secondFrame = whole.substr(secondStart, endStart - secondStart);

    {
      auto damaged = whole;
      damaged[secondStart + (endStart - secondStart) / 2] ^= 1;
      const auto result = ReadDamagedFromPrefix(
        prefixBytes,
        damaged,
        "typed recording frame digest does not match at byte " + std::to_string(secondStart),
        "typed digest damage",
        {.limit = 20}
      );
      Check(
        result.result.summary.String("status") == "damaged" && Count(result.result.summary, "damagedLine") == 3 &&
          Count(result.result.summary, "samples") == 1,
        "a wrong digest is damage after the verified prefix"
      );
    }
    {
      auto damaged = whole;
      damaged[secondStart + (endStart - secondStart) / 2] ^= 1;
      for (const auto& selection :
           {Selection{.limit = 20}, Selection{.limit = 0}, Selection{.session = 999, .limit = 20}}) {
        const auto result = ReadDamagedFromPrefix(
          prefixBytes, damaged, "typed recording frame digest does not match", "refusal under another selection",
          selection
        );
        Check(
          result.result.summary.String("status") == "damaged" && Count(result.result.summary, "samples") == 1,
          "the verified prefix and its refusal do not depend on the selection"
        );
      }
    }
    {
      auto foreign = secondFrame;
      foreign[8] = 'P';
      foreign[9] = 'R';
      foreign[10] = '0';
      foreign[11] = '2';
      redigest(foreign);
      const auto result = ReadDamagedFromPrefix(
        prefixBytes,
        prefixBytes + foreign + whole.substr(endStart),
        "identifier is not PR01 at byte " + std::to_string(secondStart),
        "foreign identifier",
        {.limit = 20}
      );
      Check(
        result.result.summary.String("status") == "not-supported" && Count(result.result.summary, "damagedLine") == 3 &&
          Count(result.result.summary, "samples") == 1,
        "a rightly digested foreign identifier is another schema, not damage"
      );
    }
    {
      auto foreign = secondFrame;
      foreign[11] = '2';
      const auto result = ReadDamagedFromPrefix(
        prefixBytes,
        prefixBytes + foreign + whole.substr(endStart),
        "digest does not match at byte " + std::to_string(secondStart),
        "foreign identifier behind a wrong digest",
        {.limit = 20}
      );
      Check(
        result.result.summary.String("status") == "damaged",
        "an identifier behind a wrong digest proves no other schema"
      );
    }
    {
      auto foreign = secondFrame;
      foreign[11] = '2';
      const auto cut = Read(prefixBytes + foreign.substr(0, 10), {.limit = 20});
      Check(
        cut.summary.String("status") == "partial-tail" && Count(cut.summary, "samples") == 1,
        "a cut foreign frame is a partial tail, its letters believed by nobody"
      );
    }
    {
      auto broken = secondFrame;
      broken[4] = static_cast<char>(0xff);
      broken[5] = static_cast<char>(0xff);
      broken[6] = static_cast<char>(0xff);
      broken[7] = static_cast<char>(0x7f);
      redigest(broken);
      const auto result = ReadDamagedFromPrefix(
        prefixBytes,
        prefixBytes + broken + whole.substr(endStart),
        "invalid PR01 typed recording frame at byte " + std::to_string(secondStart),
        "broken structure",
        {.limit = 20}
      );
      Check(
        result.result.summary.String("status") == "damaged" && Count(result.result.summary, "samples") == 1,
        "a rightly digested frame whose structure is refused is damage"
      );
    }
    {
      const auto result = ReadDamagedFromPrefix(
        whole, whole + "X", "record follows the terminal record", "byte after end", {.limit = 20}
      );
      Check(
        result.result.summary.String("status") == "contradictory" && Count(result.result.summary, "damagedLine") == 5 &&
          Count(result.result.summary, "samples") == 2 && result.result.records == Read(whole, {.limit = 20}).records,
        "one cut byte after a valid End is a contradiction, the whole prefix kept"
      );
    }
    {
      const auto result = ReadDamagedFromPrefix(
        whole, whole + whole.substr(endStart), "record follows the terminal record", "second end", {.limit = 20}
      );
      Check(
        result.result.summary.String("status") == "contradictory" && Count(result.result.summary, "damagedLine") == 5 &&
          Count(result.result.summary, "samples") == 2,
        "a second End after a valid End is a contradiction"
      );
    }
    {
      auto badDigest = whole.substr(endStart);
      badDigest[badDigest.size() / 2] ^= 1;
      const auto result = ReadDamagedFromPrefix(
        whole, whole + badDigest, "record follows the terminal record", "wrong digest after end", {.limit = 20}
      );
      Check(
        result.result.summary.String("status") == "contradictory" && Count(result.result.summary, "damagedLine") == 5 &&
          Count(result.result.summary, "samples") == 2 && result.result.records == Read(whole, {.limit = 20}).records,
        "a whole wrongly digested frame after a valid End is a contradiction, never damage"
      );
    }
    {
      auto foreign = whole.substr(endStart);
      foreign[11] = '2';
      redigest(foreign);
      const auto result = ReadDamagedFromPrefix(
        whole, whole + foreign, "record follows the terminal record", "foreign identifier after end", {.limit = 20}
      );
      Check(
        result.result.summary.String("status") == "contradictory" && Count(result.result.summary, "damagedLine") == 5 &&
          Count(result.result.summary, "samples") == 2,
        "a whole foreign frame after a valid End is a contradiction, never another schema"
      );
    }
    {
      const auto oversized = std::string("\xff\xff\xff\x7f", 4) + std::string(16, 'x');
      const auto result = ReadDamagedFromPrefix(
        whole, whole + oversized, "record follows the terminal record", "out-of-bounds claim after end", {.limit = 20}
      );
      Check(
        result.result.summary.String("status") == "contradictory" && Count(result.result.summary, "damagedLine") == 5 &&
          Count(result.result.summary, "samples") == 2,
        "an out-of-bounds claim after a valid End is a contradiction, never damage"
      );
    }
    {
      const auto cutEnd = Read(whole.substr(0, whole.size() - 1), {.limit = 20});
      Check(
        cutEnd.summary.String("status") == "partial-tail" && Count(cutEnd.summary, "samples") == 2,
        "an End cut in its digest was never a valid End: a partial tail"
      );
    }
    {
      TypedRecordingBytes repeated;
      repeated.AppendSample(1, 15, wire::Limit::Cpu, wire::Wait::Data, 22.5);
      const auto repeatedPrefix = repeated.Bytes();
      repeated.AppendSample(1, 16, wire::Limit::Cpu, wire::Wait::Data, 30.5);
      const auto result =
        ReadDamagedFromPrefix(repeatedPrefix, repeated.Bytes(), "does not follow", "sequence order", {.limit = 20});
      Check(
        result.result.summary.String("status") == "contradictory" && Count(result.result.summary, "damagedLine") == 3 &&
          Count(result.result.summary, "samples") == 1,
        "a rightly framed record out of sequence contradicts the verified prefix"
      );
    }
    {
      const auto result =
        ReadDamaged(whole.substr(headerBytes), "first complete line must be a session header", {.limit = 20});
      Check(
        result.result.summary.String("status") == "contradictory" && Count(result.result.summary, "damagedLine") == 1 &&
          Count(result.result.summary, "samples") == 0 && result.result.records.empty(),
        "a first frame that is no header is refused with an empty verified prefix"
      );
    }
  }
  /** A failed open owned through the null-safe owner is destroyed without touching the null handle. */
  void NullFileOwnerIsSafeToDestroy()
  {
    const std::shared_ptr<std::FILE> missing(
      platform::OpenSharedFile(std::filesystem::path("missing-recording-9c9c9c.scfaperf"), "rb"),
      scfa::performance::CloseTypedFile{}
    );
    Check(missing == nullptr, "a missing recording opens as null and its owner destroys safely");
  }

  /** The legacy bytes and summary of one whole old recording stand byte for byte, unchanged. */
  void LegacyOutputIsPinnedByteForByte()
  {
    const auto stream = std::string(kHeader) + Sample(1, R"({"gameTick":9})") +
      "{\"type\":\"end\",\"sequence\":\"2\"}\n";
    ScratchFile input(stream);
    std::ostringstream output;
    Inspect(input.Get(), output, {.limit = 20});
    const auto expected = std::string(kHeader) + Sample(1, R"({"gameTick":9})") +
      "{\"type\":\"summary\",\"status\":\"complete\",\"damagedLine\":null,\"damage\":null,\"samples\":1,"
      "\"metricSamples\":1,\"lastSequence\":2,\"missingSamples\":1,\"gapCount\":1,"
      "\"gaps\":[{\"from\":2,\"to\":2}],\"omittedGaps\":0,\"menuSamples\":0,\"replaySamples\":0,"
      "\"replaySegments\":[],\"replayReferences\":[],\"replayContextTruncated\":false,\"sessionContext\":null,"
      "\"sessionContextTooLarge\":false,\"matched\":1,\"emitted\":1,"
      "\"firstMatchedPosition\":{\"gameTick\":9},\"lastMatchedPosition\":{\"gameTick\":9},"
      "\"firstReplayPosition\":null,\"lastReplayPosition\":null}\n";
    Check(output.str() == expected, "legacy records and summary stand byte for byte");
  }

  /**
   * A reading that fails after delivering bytes is refused by its own class, never as a clean
   * short end: after a good saved frame and after a valid End it keeps the verified prefix
   * with a reader-failed summary, a typed prefix delivered by the failing reading keeps its
   * classification, and an old-family prefix takes the old line 1 error with no summary. The
   * in-memory failing file exists only where the platform library offers one; elsewhere this
   * case does not exist and claims nothing.
   */
  void NativeFailureDistinguishedFromShortEnd()
  {
#if defined(__linux__) || defined(__APPLE__)
    TypedRecordingBytes recording;
    recording.AppendSample(1, 15, wire::Limit::Cpu, wire::Wait::Data, 22.5);
    const auto savedPrefix = recording.Bytes();
    recording.AppendSample(2, 16, wire::Limit::Cpu, wire::Wait::Data, 30.5);
    recording.AppendEnd(2);
    const auto whole = recording.Bytes();

    const auto readFailing = [](const std::string& bytes, std::string& error) {
      FailingAfterBytesFile input(bytes);
      std::ostringstream output;
      error.clear();
      try {
        Inspect(input.Get(), output, {.limit = 20});
      } catch (const std::runtime_error& caught) {
        error = caught.what();
      }
      return output.str();
    };
    const auto recordsOf = [](const std::string& output) {
      const auto summaryStart = output.rfind('\n', output.size() - 2);
      return summaryStart == std::string::npos ? std::string{} : output.substr(0, summaryStart + 1);
    };
    const auto summaryOf = [](const std::string& output) {
      const auto summaryStart = output.rfind('\n', output.size() - 2);
      const auto offset = summaryStart == std::string::npos ? 0 : summaryStart + 1;
      auto summary = scfa::online::ParseJson(output.substr(offset));
      Check(summary.has_value(), "the inspector emits a valid JSON summary after a failed reading");
      return std::move(*summary);
    };

    {
      std::string error;
      const auto output = readFailing(savedPrefix, error);
      const auto summary = summaryOf(output);
      const auto shortClean = Read(savedPrefix, {.limit = 20});
      Check(
        summary.String("status") == "reader-failed" && Count(summary, "damagedLine") == 3 &&
          Count(summary, "samples") == 1 && recordsOf(output) == shortClean.records &&
          error.find("frame 3: cannot read typed recording frame") != std::string::npos &&
          shortClean.summary.String("status") == "interrupted",
        "a failed reading after a good saved frame is reader-failed where a clean short end is interrupted"
      );
    }
    {
      std::string error;
      const auto output = readFailing(whole, error);
      const auto summary = summaryOf(output);
      const auto clean = Read(whole, {.limit = 20});
      Check(
        summary.String("status") == "reader-failed" && Count(summary, "damagedLine") == 5 &&
          Count(summary, "samples") == 2 && recordsOf(output) == clean.records &&
          error.find("frame 5: cannot read typed recording frame") != std::string::npos &&
          clean.summary.String("status") == "complete",
        "a failed reading after a valid End keeps the whole verified prefix as reader-failed"
      );
    }
    {
      std::string error;
      const auto output = readFailing(whole.substr(0, 6), error);
      const auto summary = summaryOf(output);
      Check(
        summary.String("status") == "reader-failed" && Count(summary, "damagedLine") == 1 &&
          Count(summary, "samples") == 0 && recordsOf(output).empty() &&
          error.find("frame 1: cannot read typed recording frame") != std::string::npos,
        "a typed prefix delivered by a failing reading keeps its classification"
      );
    }
    {
      const auto legacyPrefix = std::string(kHeader).substr(0, 6);
      std::string error;
      const auto output = readFailing(legacyPrefix, error);
      Check(
        output.empty() && error == "line 1: cannot read recording",
        "a failed reading on the old family takes the old line 1 error with no summary"
      );
    }
#endif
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
    DamagedRecordRollsBackOnlyItsOwnFacts,
    DamageKeepsHeaderAndIoDistinctions,
    TypedTransportDistinguishesEndFailureAndDeliveredBytes,
    TypedRefusalsReportTheVerifiedPrefix,
    NullFileOwnerIsSafeToDestroy,
    LegacyOutputIsPinnedByteForByte,
    NativeFailureDistinguishedFromShortEnd,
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
