// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/telemetry/adapters/file/PerformanceRecordingFile.h"

#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <expected>
#include <filesystem>
#include <fstream>
#include <limits>
#include <map>
#include <memory>
#include <random>
#include <semaphore>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "PerformanceRecording_generated.h"

#include "../../src/platform/OpenFile.h"
#include "../../tools/performance/adapters/file/Recording.h"
#include "../../tools/performance/adapters/file/TypedFileRead.h"
#include "moho/render/PerformanceJson.h"
#include "moho/render/PerformanceReading.h"
#include "moho/telemetry/adapters/file/PerformanceRecording.h"
#include "moho/telemetry/core/schedule/RecordingSampleSchedule.h"
#include "netlink/Json.h"

#if SCFA_PLATFORM_POSIX && GTEST_HAS_DEATH_TEST
#include <csignal>
#include <sys/resource.h>
#endif

namespace moho::perfpanel
{
  namespace
  {
    class PerformanceRecordingFileTest : public testing::Test
    {
    protected:
      void SetUp() override
      {
        mDirectory = std::filesystem::temp_directory_path() /
          ("scfa-performance-recording-" + std::to_string(std::random_device{}()));
        ASSERT_TRUE(std::filesystem::create_directory(mDirectory));
        mOwned = true;
        mPath = mDirectory / std::filesystem::path(u8"performance-μ.scfaperf");
      }

      void TearDown() override
      {
        if (mOwned) {
          std::error_code error;
          (void)std::filesystem::remove_all(mDirectory, error);
          EXPECT_FALSE(error);
        }
      }

      std::filesystem::path mDirectory;
      std::filesystem::path mPath;
      bool mOwned = false;
    };

    using scfa::netlink::JsonValue;
    using scfa::netlink::ParseJson;

    std::expected<std::vector<JsonValue>, std::string> InspectRows(
      const std::filesystem::path& path
    )
    {
      const std::shared_ptr<std::FILE> input(
        platform::OpenSharedFile(path, "rb"), scfa::performance::CloseTypedFile{}
      );
      if (!input) {
        return std::unexpected(std::string{"cannot read the test recording"});
      }
      std::stringstream output;
      scfa::performance::Inspect(input.get(), output, {.limit = 8});
      std::vector<JsonValue> rows;
      for (std::string line; std::getline(output, line);) {
        auto row = ParseJson(line);
        if (!row) {
          return std::unexpected(row.error());
        }
        rows.push_back(std::move(*row));
      }
      return rows;
    }

    void ExpectSameReading(
      const JsonValue& actual,
      const JsonValue& expected
    )
    {
      ASSERT_EQ(actual.GetKind(), expected.GetKind());
      if (expected.IsObject()) {
        ASSERT_EQ(actual.Size(), expected.Size());
        for (const auto& [key, value] : expected.Members()) {
          SCOPED_TRACE(key);
          ASSERT_NE(actual.Find(key), nullptr);
          ExpectSameReading(actual.Get(key), value);
        }
      } else if (expected.IsArray()) {
        ASSERT_EQ(actual.Size(), expected.Size());
        for (std::size_t i = 0; i < expected.Size(); ++i) {
          SCOPED_TRACE(i);
          ExpectSameReading(actual[i], expected[i]);
        }
      } else if (expected.IsNumber()) {
        if (expected.IsInteger() && actual.IsInteger()) {
          EXPECT_EQ(actual.AsInt(), expected.AsInt());
        } else {
          EXPECT_DOUBLE_EQ(actual.AsDouble(), expected.AsDouble());
        }
      } else if (expected.IsBool()) {
        EXPECT_EQ(actual.AsBool(), expected.AsBool());
      } else if (expected.IsString()) {
        EXPECT_EQ(actual.AsString(), expected.AsString());
      }
    }

    // The writer can end before the seam, when its thread cannot start or its directories cannot be made, so
    // waiting on the semaphore alone would hang there. Waiting for one fixed duration would fail a writer that is
    // only late under load. This loop ends on either event, however long that takes; the short slice only bounds
    // how often the finished flag is re-read, and no duration decides the result.
    bool WaitForWriterAtSeamOrFinished(
      const PerformanceRecording& recording,
      std::binary_semaphore& writerHeld
    )
    {
      while (!writerHeld.try_acquire_for(std::chrono::milliseconds(1))) {
        if (recording.IsFinished()) {
          return false;
        }
      }
      return true;
    }

    void ExpectDecision(
      const RecordingSampleSchedule::Decision& actual,
      const bool drainTrace,
      const bool collectMetrics
    )
    {
      EXPECT_EQ(actual.drainTrace, drainTrace);
      EXPECT_EQ(actual.collectMetrics, collectMetrics);
    }

    void ExpectOffer(
      const RecordingSampleSchedule::Decision& actual,
      const bool drainTrace,
      const bool collectMetrics,
      const bool terminal,
      const std::int64_t interval,
      const std::int64_t moment
    )
    {
      ExpectDecision(actual, drainTrace, collectMetrics);
      EXPECT_EQ(actual.terminal, terminal);
      EXPECT_EQ(actual.interval, interval);
      EXPECT_EQ(actual.moment, moment);
    }

    // Schedule times in this file are steady nanoseconds; Ms turns a millisecond count into one.
    constexpr std::int64_t Ms(
      const std::int64_t milliseconds
    ) noexcept
    {
      return milliseconds * 1'000'000;
    }

    // The caller's order: plan, then complete the attempt with that decision.
    RecordingSampleSchedule::Decision PlanAndComplete(
      RecordingSampleSchedule& schedule,
      const std::int64_t now,
      const bool terminal = false
    )
    {
      const auto decision = schedule.Plan(now, terminal);
      schedule.CompleteAttempt(decision);
      return decision;
    }
  } // namespace

  TEST_F(
    PerformanceRecordingFileTest,
    CompleteRecordsAreAvailableBeforeCloseAndShowGaps
  )
  {
    auto writer = PerformanceRecordingFile::Open(mPath, {.engineBuild = "main"});
    ASSERT_TRUE(writer.has_value());
    Reading reading;
    reading.gpuMs = 0.0;
    ASSERT_TRUE(writer->Append(1, reading, {}));
    reading.memory = 9'223'372'036'854'775'807ULL;
    ASSERT_TRUE(writer->Append(3, reading, {}));

    const auto liveResult = InspectRows(mPath);
    ASSERT_TRUE(liveResult) << liveResult.error();
    const auto& live = *liveResult;
    ASSERT_EQ(live.size(), 4U);
    EXPECT_EQ(live[0].Get("metadata").Get("engineBuild").AsString(), "main");
    EXPECT_EQ(live[1].Get("sequence").AsString(), "1");
    EXPECT_FALSE(live[1].Get("raw").Get("metrics").Get("gpuMs").IsNull());
    EXPECT_EQ(live[1].Get("raw").Get("metrics").Get("gpuMs").AsDouble(), 0.0);
    EXPECT_EQ(live[2].Get("sequence").AsString(), "3");
    EXPECT_EQ(live[2].Get("raw").Get("metrics").Get("memoryBytes").AsInt(), 9'223'372'036'854'775'807LL);
    EXPECT_EQ(live.back().Get("status").AsString(), "interrupted");
    EXPECT_EQ(live.back().Get("missingSamples").AsInt(), 1);
    EXPECT_EQ(live.back().Get("gaps")[0].Get("from").AsInt(), 2);

    ASSERT_TRUE(writer->Finish(5));
    const auto completeResult = InspectRows(mPath);
    ASSERT_TRUE(completeResult) << completeResult.error();
    const auto& complete = *completeResult;
    ASSERT_EQ(complete.size(), 4U);
    EXPECT_EQ(complete.back().Get("status").AsString(), "complete");
    EXPECT_EQ(complete.back().Get("samples").AsInt(), 2);
    EXPECT_EQ(complete.back().Get("lastSequence").AsInt(), 5);
    EXPECT_EQ(complete.back().Get("missingSamples").AsInt(), 3);
    EXPECT_EQ(complete.back().Get("gaps")[0].Get("from").AsInt(), 2);
  }

  TEST_F(
    PerformanceRecordingFileTest,
    MatchVersionFactsRoundTripAFallbackIsNotARead
  )
  {
    auto writer = PerformanceRecordingFile::Open(
      mPath,
      {
        .engineBuild = "main",
        .mountedOutcome = RecordingMountedOutcome::FileNotFound,
        .mountedFallback = 3835,
      }
    );
    ASSERT_TRUE(writer.has_value());
    Reading reading;
    reading.fps = 30.0;
    const RecordingPosition fallback{
      .gameVersion = 3835,
      .selectedBy = RecordingSelectedBy::GameDataFallback,
      .mountedOutcome = RecordingMountedOutcome::FileNotFound,
      .mountedFallback = 3835,
    };
    ASSERT_TRUE(writer->Append(1, reading, fallback));
    const RecordingPosition observed{
      .gameVersion = 3841,
      .selectedBy = RecordingSelectedBy::GameData,
      .mountedOutcome = RecordingMountedOutcome::Value,
      .mountedValue = 3841,
    };
    ASSERT_TRUE(writer->Append(2, reading, observed));

    const auto rowsResult = InspectRows(mPath);
    ASSERT_TRUE(rowsResult) << rowsResult.error();
    const auto& rows = *rowsResult;
    ASSERT_EQ(rows.size(), 4U);
    const auto& metadata = rows[0].Get("metadata");
    EXPECT_TRUE(metadata.Get("dataVersion").IsNull());
    EXPECT_EQ(metadata.Get("mountedOutcome").AsString(), "FileNotFound");
    EXPECT_TRUE(metadata.Get("mountedValue").IsNull());
    EXPECT_EQ(metadata.Get("mountedFallback").AsInt(), 3835);
    const auto& fallbackPosition = rows[1].Get("raw").Get("position");
    EXPECT_EQ(fallbackPosition.Get("gameVersion").AsInt(), 3835);
    EXPECT_EQ(fallbackPosition.Get("selectedBy").AsString(), "GameDataFallback");
    EXPECT_EQ(fallbackPosition.Get("mountedOutcome").AsString(), "FileNotFound");
    EXPECT_TRUE(fallbackPosition.Get("mountedValue").IsNull());
    EXPECT_EQ(fallbackPosition.Get("mountedFallback").AsInt(), 3835);
    const auto& observedPosition = rows[2].Get("raw").Get("position");
    EXPECT_EQ(observedPosition.Get("gameVersion").AsInt(), 3841);
    EXPECT_EQ(observedPosition.Get("selectedBy").AsString(), "GameData");
    EXPECT_EQ(observedPosition.Get("mountedOutcome").AsString(), "Value");
    EXPECT_EQ(observedPosition.Get("mountedValue").AsInt(), 3841);
    EXPECT_TRUE(observedPosition.Get("mountedFallback").IsNull());
  }

  TEST_F(
    PerformanceRecordingFileTest,
    SampleEnvelopeRoundTripsSuppliedAndUnavailableTickAndReplay
  )
  {
    Reading reading;
    reading.fps = 30.0;
    reading.longest = {std::nullopt, 32};
    reading.scene.width = 1920;
    reading.scene.height = 1080;
    reading.scene.players.push_back({.name = "InventedPeer", .linked = true});
    const RecordingPosition suppliedPosition{
      .elapsedNs = 123'456'789,
      .session = 1,
      .replaySegment = 2,
      .gameTick = 913,
      .presentSerial = 17,
      .replay =
        RecordingPosition::Replay{
          "viewer", "invented-skirmish-replay", "invented-online-id", std::string("invented-companion.SCFAReplay")
        },
      .gameVersion = 3701,
      .playingReplay = true,
    };
    auto writer = PerformanceRecordingFile::Open(mPath, {.engineBuild = "invented-main", .engineDirty = true});
    ASSERT_TRUE(writer.has_value());
    ASSERT_TRUE(writer->Append(1, reading, suppliedPosition));
    ASSERT_TRUE(writer->Append(2, reading, {}));
    // A third sample through the same writer carries a server link with its lanes, network history, kinds and
    // ticks, each with values no other field shares. The second lane counts nothing finite, so it stores its cause.
    auto extended = reading;
    // No pixel size is known for this sample, but its 3D scale is finite and not the default, so the scale is
    // recorded beside the absent size and its NoPictureSize reasons.
    extended.scene.width = 0;
    extended.scene.height = 0;
    extended.scene.worldShare = 0.625;
    extended.scene.ticks = {{.age = 0.25f, .ms = 11.5f}, {.age = 1.75f, .ms = 13.25f}};
    extended.scene.kinds = {
      {.name = "Performance", .members = {0, 2, 4}},
      {.name = "Efficiency", .members = {1, 3, 5, 7}},
    };
    extended.scene.server = ServerLink{
      .pingMs = 18.5,
      .lossPercent = 0.75,
      .reconnects = 2,
      .lateViews = 9'001,
      .late95Ms = 44.5,
      .madeUp = 8'002,
      .missing = 7'003,
      .waitedSeconds = 1.25,
      .catchUps = 6'004,
      .predicts = true,
      .corrections = 5'005,
      .correctionMean = 0.625,
      .lanes =
        {
          {.name = "invented-lane-a", .bytesPerSecond = 1111.5},
          {.name = "invented-lane-b", .bytesPerSecond = std::numeric_limits<double>::quiet_NaN()},
        },
      .linkObserved = true,
      .latenessObserved = true,
    };
    extended.scene.net.columns = {
      {.pingMs = 21.5f, .steps = 3.0f, .waited = true, .stepsObserved = true},
      {.pingMs = 0.0f, .steps = -1.0f, .waited = false, .stepsObserved = false},
    };
    extended.scene.net.jitterMs = 1.75;
    extended.scene.net.jitterObserved = true;
    extended.scene.net.receivedPerSecond = 101.5;
    extended.scene.net.sentPerSecond = 202.5;
    extended.scene.net.resendsPerSecond = 3.25;
    extended.scene.net.copiesPerSecond = 4.75;
    extended.scene.net.bytesPerSecond = 303.5;
    extended.scene.net.rateObserved = {true, true, true, true, true};
    extended.scene.net.waits = 7;
    extended.scene.net.waitedSeconds = 0.875;
    extended.scene.net.waitsSince = 0.375;
    extended.scene.net.waitsFor = "InventedPeer";
    extended.scene.net.last = {
      .at = 987.5,
      .pingMs = 23.5f,
      .sent = 10'001,
      .received = 20'002,
      .resends = 3'003,
      .copies = 4'004,
      .counted = true,
      .step = 111,
      .ready = 11,
      .coming = 12,
      .queued = 13,
      .paused = false,
      .wait = Wait::Data,
      .waitsFor = "InventedPeer",
      .server = true,
      .depth = 2.5,
      .target = 5,
      .starved = 6,
      .bytes = 777'000,
      .simulatedHere = true,
    };
    ASSERT_TRUE(writer->Append(3, extended, {}));
    ASSERT_TRUE(writer->Finish(3));

    const auto rowsResult = InspectRows(mPath);
    ASSERT_TRUE(rowsResult) << rowsResult.error();
    const auto& rows = *rowsResult;
    ASSERT_EQ(rows.size(), 5U);
    EXPECT_TRUE(rows[0].Get("metadata").Get("engineDirty").AsBool());
    const auto dump = ParseJson(ToJson(reading));
    ASSERT_TRUE(dump) << dump.error();
    EXPECT_EQ(dump->Get("format").AsInt(), 1);

    EXPECT_EQ(rows[1].Get("type").AsString(), "sample");
    EXPECT_EQ(rows[1].Get("sequence").AsString(), "1");
    const auto& raw = rows[1].Get("raw");
    ASSERT_TRUE(raw.IsObject());
    EXPECT_EQ(raw.Size(), 3U);
    const auto& position = raw.Get("position");
    EXPECT_EQ(position.Get("elapsedNs").AsInt(), 123'456'789);
    EXPECT_EQ(position.Get("session").AsInt(), 1);
    EXPECT_EQ(position.Get("replaySegment").AsInt(), 2);
    EXPECT_TRUE(position.Get("gameTick").IsInteger());
    EXPECT_EQ(position.Get("gameTick").AsInt(), 913);
    EXPECT_EQ(position.Get("presentSerial").AsInt(), 17);
    EXPECT_EQ(position.Get("replay").Get("kind").AsString(), "viewer");
    EXPECT_EQ(position.Get("replay").Get("source").AsString(), "invented-skirmish-replay");
    EXPECT_EQ(position.Get("replay").Get("onlineId").AsString(), "invented-online-id");
    EXPECT_EQ(position.Get("replay").Get("companionName").AsString(), "invented-companion.SCFAReplay");
    EXPECT_EQ(position.Get("gameVersion").AsInt(), 3701);
    EXPECT_TRUE(position.Get("playingReplay").AsBool());
    ExpectSameReading(raw.Get("metrics"), dump->Get("raw"));
    EXPECT_EQ(raw.Get("metrics").Get("scene").Get("players")[0].Get("name").AsString(), "player 1");
    EXPECT_EQ(raw.Get("unavailable").Get("gpuMs").AsString(), "NoUsageYet");
    EXPECT_EQ(raw.Get("unavailable").Get("scene").Get("server").AsString(), "NoServerSession");

    EXPECT_EQ(rows[2].Get("type").AsString(), "sample");
    EXPECT_EQ(rows[2].Get("sequence").AsString(), "2");
    const auto& secondPosition = rows[2].Get("raw").Get("position");
    EXPECT_EQ(secondPosition.Get("elapsedNs").AsInt(), 0);
    for (const auto* key : {"session", "replaySegment", "gameTick", "presentSerial", "replay", "gameVersion"}) {
      SCOPED_TRACE(key);
      EXPECT_NE(secondPosition.Find(key), nullptr);
      EXPECT_TRUE(secondPosition.Get(key).IsNull());
    }
    EXPECT_NE(secondPosition.Find("playingReplay"), nullptr);
    EXPECT_FALSE(secondPosition.Get("playingReplay").AsBool());
    ExpectSameReading(rows[2].Get("raw").Get("metrics"), raw.Get("metrics"));

    const auto& extendedRaw = rows[3].Get("raw");
    const auto& scene = extendedRaw.Get("metrics").Get("scene");
    const auto& server = scene.Get("server");
    EXPECT_DOUBLE_EQ(server.Get("pingMs").AsDouble(), 18.5);
    ASSERT_EQ(server.Get("lanes").Size(), 2U);
    EXPECT_EQ(server.Get("lanes")[0].Get("name").AsString(), "invented-lane-a");
    EXPECT_DOUBLE_EQ(server.Get("lanes")[0].Get("bytesPerSecond").AsDouble(), 1111.5);
    EXPECT_EQ(server.Get("lanes")[1].Get("name").AsString(), "invented-lane-b");
    EXPECT_TRUE(server.Get("lanes")[1].Get("bytesPerSecond").IsNull());
    const auto& laneReasons = extendedRaw.Get("unavailable").Get("scene").Get("server").Get("lanes");
    ASSERT_EQ(laneReasons.Size(), 1U);
    EXPECT_EQ(laneReasons[0].Get("index").AsInt(), 1);
    EXPECT_EQ(laneReasons[0].Get("fields").Get("bytesPerSecond").AsString(), "ValueNotFinite");
    EXPECT_DOUBLE_EQ(scene.Get("worldShare").AsDouble(), 0.625);
    EXPECT_TRUE(scene.Get("widthPixels").IsNull());
    EXPECT_TRUE(scene.Get("heightPixels").IsNull());
    const auto& sceneReasons = extendedRaw.Get("unavailable").Get("scene");
    EXPECT_EQ(sceneReasons.Get("widthPixels").AsString(), "NoPictureSize");
    EXPECT_EQ(sceneReasons.Get("heightPixels").AsString(), "NoPictureSize");
    EXPECT_EQ(sceneReasons.Find("worldShare"), nullptr);
    ASSERT_EQ(scene.Get("ticks").Size(), 2U);
    EXPECT_DOUBLE_EQ(scene.Get("ticks")[0].Get("ageSeconds").AsDouble(), 0.25);
    EXPECT_DOUBLE_EQ(scene.Get("ticks")[0].Get("tickMs").AsDouble(), 11.5);
    EXPECT_DOUBLE_EQ(scene.Get("ticks")[1].Get("ageSeconds").AsDouble(), 1.75);
    EXPECT_DOUBLE_EQ(scene.Get("ticks")[1].Get("tickMs").AsDouble(), 13.25);
    ASSERT_EQ(scene.Get("kinds").Size(), 2U);
    EXPECT_EQ(scene.Get("kinds")[0].Get("name").AsString(), "Performance");
    ASSERT_EQ(scene.Get("kinds")[0].Get("members").Size(), 3U);
    EXPECT_EQ(scene.Get("kinds")[0].Get("members")[0].AsInt(), 0);
    EXPECT_EQ(scene.Get("kinds")[0].Get("members")[1].AsInt(), 2);
    EXPECT_EQ(scene.Get("kinds")[0].Get("members")[2].AsInt(), 4);
    EXPECT_EQ(scene.Get("kinds")[1].Get("name").AsString(), "Efficiency");
    ASSERT_EQ(scene.Get("kinds")[1].Get("members").Size(), 4U);
    EXPECT_EQ(scene.Get("kinds")[1].Get("members")[1].AsInt(), 3);
    EXPECT_EQ(scene.Get("kinds")[1].Get("members")[3].AsInt(), 7);
    const auto& net = scene.Get("net");
    ASSERT_EQ(net.Get("columns").Size(), 2U);
    EXPECT_DOUBLE_EQ(net.Get("columns")[0].Get("pingMs").AsDouble(), 21.5);
    EXPECT_DOUBLE_EQ(net.Get("columns")[0].Get("steps").AsDouble(), 3.0);
    EXPECT_TRUE(net.Get("columns")[0].Get("waited").AsBool());
    EXPECT_TRUE(net.Get("columns")[1].Get("pingMs").IsNull());
    EXPECT_DOUBLE_EQ(net.Get("jitterMs").AsDouble(), 1.75);
    EXPECT_DOUBLE_EQ(net.Get("receivedPacketsPerSecond").AsDouble(), 101.5);
    EXPECT_DOUBLE_EQ(net.Get("sentPacketsPerSecond").AsDouble(), 202.5);
    EXPECT_DOUBLE_EQ(net.Get("bytesPerSecond").AsDouble(), 303.5);
    EXPECT_EQ(net.Get("waitsFor").AsString(), "player 1");
    const auto& last = net.Get("last");
    EXPECT_DOUBLE_EQ(last.Get("pingMs").AsDouble(), 23.5);
    EXPECT_EQ(last.Get("sentPackets").AsInt(), 10'001);
    EXPECT_EQ(last.Get("receivedPackets").AsInt(), 20'002);
    EXPECT_EQ(last.Get("step").AsInt(), 111);
    EXPECT_DOUBLE_EQ(last.Get("depthSteps").AsDouble(), 2.5);
    EXPECT_TRUE(last.Get("server").AsBool());
    EXPECT_EQ(last.Get("waitsFor").AsString(), "player 1");
    EXPECT_EQ(last.Get("wait").AsString(), "data");

    EXPECT_EQ(rows.back().Get("status").AsString(), "complete");
    EXPECT_EQ(rows.back().Get("samples").AsInt(), 3);
    EXPECT_EQ(rows.back().Get("lastSequence").AsInt(), 3);
  }

  TEST_F(
    PerformanceRecordingFileTest,
    SceneCountersScaleAndSizeEachStandOnTheirOwnFact
  )
  {
    // Each scene fact stands alone: a dimension is told only when that side was told, the finite scale beside any
    // absent size, and the draw counters only when a completed frame backs them, a measured 0 included. Counters no
    // completed frame backs stay null under their keys with their own reason, whatever size or count they carry.
    const auto sample = [](
                          const int width,
                          const int height,
                          const double share,
                          const bool observed,
                          const std::uint32_t draws,
                          const std::uint64_t triangles
                        ) {
      Reading reading;
      reading.scene.width = width;
      reading.scene.height = height;
      reading.scene.worldShare = share;
      reading.scene.drawsObserved = observed;
      reading.scene.drawCalls = draws;
      reading.scene.triangles = triangles;
      return reading;
    };
    const Reading both = sample(1920, 1080, 0.5, true, 0, 0);
    const Reading widthOnly = sample(1920, 0, 0.5, true, 0, 0);
    const Reading heightOnly = sample(0, 1080, 0.5, true, 0, 0);
    const Reading neither = sample(0, 0, 0.625, true, 7, 9);
    const Reading nonFinite = sample(0, 0, std::numeric_limits<double>::quiet_NaN(), true, 0, 0);
    const Reading unobserved = sample(1920, 1080, 0.5, false, 7, 9);
    auto writer = PerformanceRecordingFile::Open(mPath, {.engineBuild = "invented-main"});
    ASSERT_TRUE(writer.has_value());
    ASSERT_TRUE(writer->Append(1, both, {}));
    ASSERT_TRUE(writer->Append(2, widthOnly, {}));
    ASSERT_TRUE(writer->Append(3, heightOnly, {}));
    ASSERT_TRUE(writer->Append(4, neither, {}));
    ASSERT_TRUE(writer->Append(5, nonFinite, {}));
    ASSERT_TRUE(writer->Append(6, unobserved, {}));
    ASSERT_TRUE(writer->Finish(6));

    const auto rowsResult = InspectRows(mPath);
    ASSERT_TRUE(rowsResult) << rowsResult.error();
    const auto& rows = *rowsResult;
    ASSERT_EQ(rows.size(), 8U);
    const auto sceneOf = [&rows](const std::size_t row) -> const JsonValue& {
      return rows[row].Get("raw").Get("metrics").Get("scene");
    };
    const auto reasonsOf = [&rows](const std::size_t row) -> const JsonValue& {
      return rows[row].Get("raw").Get("unavailable").Get("scene");
    };
    const auto expectNull = [](const JsonValue& scene, const JsonValue& reasons, const char* key, const char* cause) {
      SCOPED_TRACE(key);
      ASSERT_NE(scene.Find(key), nullptr);
      EXPECT_TRUE(scene.Get(key).IsNull());
      EXPECT_EQ(reasons.Get(key).AsString(), cause);
    };
    const auto expectInt = [](const JsonValue& scene, const char* key, const int expected) {
      SCOPED_TRACE(key);
      ASSERT_NE(scene.Find(key), nullptr);
      EXPECT_TRUE(scene.Get(key).IsNumber());
      EXPECT_EQ(scene.Get(key).AsInt(), expected);
    };
    const auto expectDouble = [](const JsonValue& scene, const char* key, const double expected) {
      SCOPED_TRACE(key);
      ASSERT_NE(scene.Find(key), nullptr);
      EXPECT_TRUE(scene.Get(key).IsNumber());
      EXPECT_DOUBLE_EQ(scene.Get(key).AsDouble(), expected);
    };

    const auto& bothScene = sceneOf(1);
    expectInt(bothScene, "widthPixels", 1920);
    expectInt(bothScene, "heightPixels", 1080);
    expectDouble(bothScene, "worldShare", 0.5);
    expectInt(bothScene, "drawCalls", 0);
    expectInt(bothScene, "triangles", 0);
    for (const auto* key : {"widthPixels", "heightPixels", "worldShare", "drawCalls", "triangles"}) {
      SCOPED_TRACE(key);
      EXPECT_EQ(reasonsOf(1).Find(key), nullptr);
    }

    const auto& widthScene = sceneOf(2);
    expectInt(widthScene, "widthPixels", 1920);
    expectNull(widthScene, reasonsOf(2), "heightPixels", "NoPictureSize");
    expectDouble(widthScene, "worldShare", 0.5);
    expectInt(widthScene, "drawCalls", 0);
    expectInt(widthScene, "triangles", 0);

    const auto& heightScene = sceneOf(3);
    expectNull(heightScene, reasonsOf(3), "widthPixels", "NoPictureSize");
    expectInt(heightScene, "heightPixels", 1080);
    expectDouble(heightScene, "worldShare", 0.5);
    expectInt(heightScene, "drawCalls", 0);
    expectInt(heightScene, "triangles", 0);

    const auto& neitherScene = sceneOf(4);
    expectNull(neitherScene, reasonsOf(4), "widthPixels", "NoPictureSize");
    expectNull(neitherScene, reasonsOf(4), "heightPixels", "NoPictureSize");
    expectDouble(neitherScene, "worldShare", 0.625);
    expectInt(neitherScene, "drawCalls", 7);
    expectInt(neitherScene, "triangles", 9);
    // The preview dump and the typed recording say the same common scene data, with no picture size at all.
    const auto dump = ParseJson(ToJson(neither));
    ASSERT_TRUE(dump) << dump.error();
    ExpectSameReading(neitherScene, dump->Get("raw").Get("scene"));

    const auto& nonFiniteScene = sceneOf(5);
    expectNull(nonFiniteScene, reasonsOf(5), "worldShare", "ValueNotFinite");
    expectInt(nonFiniteScene, "drawCalls", 0);
    expectInt(nonFiniteScene, "triangles", 0);

    const auto& unobservedScene = sceneOf(6);
    expectInt(unobservedScene, "widthPixels", 1920);
    expectInt(unobservedScene, "heightPixels", 1080);
    expectDouble(unobservedScene, "worldShare", 0.5);
    expectNull(unobservedScene, reasonsOf(6), "drawCalls", "NoFrameDrawnYet");
    expectNull(unobservedScene, reasonsOf(6), "triangles", "NoFrameDrawnYet");
    EXPECT_EQ(rows.back().Get("status").AsString(), "complete");
  }

  /**
   * Older metadata carried a replay reference with no companion name. It still round-trips, with the name
   * absent (null) rather than invented; the additive field stays optional for such recordings.
   */
  TEST_F(
    PerformanceRecordingFileTest,
    AReplayWithoutACompanionNameKeepsTheNameAbsent
  )
  {
    Reading reading;
    const RecordingPosition position{
      .session = 1,
      .replaySegment = 1,
      .replay = RecordingPosition::Replay{"localFile", "invented-source"},
      .playingReplay = true,
    };
    auto writer = PerformanceRecordingFile::Open(mPath, {.engineBuild = "invented-main"});
    ASSERT_TRUE(writer.has_value());
    ASSERT_TRUE(writer->Append(1, reading, position));
    ASSERT_TRUE(writer->Finish(1));

    const auto rowsResult = InspectRows(mPath);
    ASSERT_TRUE(rowsResult) << rowsResult.error();
    const auto& rows = *rowsResult;
    ASSERT_EQ(rows.size(), 3U);
    const auto& replay = rows[1].Get("raw").Get("position").Get("replay");
    ASSERT_TRUE(replay.IsObject());
    EXPECT_TRUE(replay.Get("companionName").IsNull());
  }

  TEST_F(
    PerformanceRecordingFileTest,
    AnIncompleteTailDoesNotHideEarlierRecords
  )
  {
    std::uintmax_t firstFrameEnd = 0;
    {
      auto writer = PerformanceRecordingFile::Open(mPath);
      ASSERT_TRUE(writer.has_value());
      ASSERT_TRUE(writer->Append(1, {}, {}));
      firstFrameEnd = std::filesystem::file_size(mPath);
      ASSERT_TRUE(writer->Append(2, {}, {}));
    }
    std::filesystem::resize_file(mPath, firstFrameEnd + 12);
    const auto interruptedResult = InspectRows(mPath);
    ASSERT_TRUE(interruptedResult) << interruptedResult.error();
    const auto& interrupted = *interruptedResult;
    ASSERT_EQ(interrupted.size(), 3U);
    EXPECT_EQ(interrupted[1].Get("sequence").AsString(), "1");
    EXPECT_EQ(interrupted.back().Get("status").AsString(), "partial-tail");
    EXPECT_EQ(interrupted.back().Get("samples").AsInt(), 1);
  }

  TEST_F(
    PerformanceRecordingFileTest,
    RefusesExistingFilesMissingDirectoriesAndInvalidAppends
  )
  {
    const auto absent = PerformanceRecordingFile::Open(mDirectory / "absent" / "recording.scfaperf");
    ASSERT_FALSE(absent.has_value());
    EXPECT_EQ(absent.error().cause, RecordingFileFailure::Open);

    auto writer = PerformanceRecordingFile::Open(mPath);
    ASSERT_TRUE(writer.has_value());
    const auto duplicate = PerformanceRecordingFile::Open(mPath);
    ASSERT_FALSE(duplicate.has_value());
    EXPECT_EQ(duplicate.error().cause, RecordingFileFailure::Open);

    const auto invalid = writer->Append(1, {}, {.replay = RecordingPosition::Replay{}});
    ASSERT_FALSE(invalid.has_value());
    EXPECT_EQ(invalid.error().cause, RecordingFileFailure::InvalidPayload);
    ASSERT_TRUE(writer->Append(1, {}, {}));
    const auto repeated = writer->Append(1, {}, {});
    ASSERT_FALSE(repeated.has_value());
    EXPECT_EQ(repeated.error().cause, RecordingFileFailure::Sequence);
    const auto earlyEnd = writer->Finish(0);
    ASSERT_FALSE(earlyEnd.has_value());
    EXPECT_EQ(earlyEnd.error().cause, RecordingFileFailure::Sequence);
    ASSERT_TRUE(writer->Finish(1));
    const auto stopped = writer->Append(2, {}, {});
    ASSERT_FALSE(stopped.has_value());
    EXPECT_EQ(stopped.error().cause, RecordingFileFailure::Stopped);
    const auto readingResult = InspectRows(mPath);
    ASSERT_TRUE(readingResult) << readingResult.error();
    const auto& reading = *readingResult;
    ASSERT_EQ(reading.size(), 3U);
    EXPECT_EQ(reading.back().Get("samples").AsInt(), 1);
    EXPECT_EQ(reading.back().Get("status").AsString(), "complete");
  }

  TEST_F(
    PerformanceRecordingFileTest,
    ACountedZeroIsStoredAsZeroAndAnUncountedSpanAsItsCause
  )
  {
    // A span that counted a 0 stores 0 with no reason beside it; a span that counted nothing stores its reason. A
    // processor is no different, and a counted negative speed keeps its sign.
    Reading reading;
    reading.processors = {0.0, std::nullopt};
    reading.longest = {0.0f, std::nullopt};
    reading.longestWork = {0.0f, std::nullopt};
    reading.speeds = {0.0f, std::nullopt, -0.5f};
    reading.frameInWindow = true;
    // The same counted zero with a renderer that tells no waits: the frame longest stands, the work longest does
    // not. And with no frame in the window at all, neither scalar stands.
    Reading noWaits = reading;
    noWaits.waitsTold = false;
    Reading absent = reading;
    absent.frameInWindow = false;
    absent.longest = {std::nullopt, std::nullopt};
    absent.longestWork = {std::nullopt, std::nullopt};
    auto writer = PerformanceRecordingFile::Open(mPath);
    ASSERT_TRUE(writer.has_value());
    ASSERT_TRUE(writer->Append(1, reading, {}));
    ASSERT_TRUE(writer->Append(2, noWaits, {}));
    ASSERT_TRUE(writer->Append(3, absent, {}));
    ASSERT_TRUE(writer->Finish(3));

    const auto rowsResult = InspectRows(mPath);
    ASSERT_TRUE(rowsResult) << rowsResult.error();
    const auto& rows = *rowsResult;
    ASSERT_EQ(rows.size(), 5U);
    const auto& metrics = rows[1].Get("raw").Get("metrics");
    const auto& unavailable = rows[1].Get("raw").Get("unavailable");
    const auto& shares = metrics.Get("processorShares");
    ASSERT_EQ(shares.Size(), 2u);
    EXPECT_TRUE(shares[0].IsNumber());
    EXPECT_DOUBLE_EQ(shares[0].AsDouble(), 0.0);
    EXPECT_TRUE(shares[1].IsNull());
    const auto& shareCause = unavailable.Get("processorShares");
    ASSERT_EQ(shareCause.Size(), 1u);
    EXPECT_EQ(shareCause[0].Get("index").AsInt(), 1);
    EXPECT_EQ(shareCause[0].Get("cause").AsString(), "NoTimePassed");

    const auto& longest = metrics.Get("longestMsByColumn");
    ASSERT_EQ(longest.Size(), 2u);
    EXPECT_TRUE(longest[0].IsNumber());
    EXPECT_DOUBLE_EQ(longest[0].AsDouble(), 0.0);
    EXPECT_TRUE(longest[1].IsNull());
    const auto& longestCause = unavailable.Get("longestMsByColumn");
    ASSERT_EQ(longestCause.Size(), 1u);
    EXPECT_EQ(longestCause[0].Get("index").AsInt(), 1);
    EXPECT_EQ(longestCause[0].Get("cause").AsString(), "NoValueInColumn");

    const auto& work = metrics.Get("longestWorkMsByColumn");
    ASSERT_EQ(work.Size(), 2u);
    EXPECT_TRUE(work[0].IsNumber());
    EXPECT_DOUBLE_EQ(work[0].AsDouble(), 0.0);
    EXPECT_TRUE(work[1].IsNull());

    const auto& speeds = metrics.Get("speedSharesByBeat");
    ASSERT_EQ(speeds.Size(), 3u);
    EXPECT_TRUE(speeds[0].IsNumber());
    EXPECT_DOUBLE_EQ(speeds[0].AsDouble(), 0.0);
    EXPECT_TRUE(speeds[1].IsNull());
    EXPECT_TRUE(speeds[2].IsNumber());
    EXPECT_DOUBLE_EQ(speeds[2].AsDouble(), -0.5);
    const auto& speedCause = unavailable.Get("speedSharesByBeat");
    ASSERT_EQ(speedCause.Size(), 1u);
    EXPECT_EQ(speedCause[0].Get("index").AsInt(), 1);
    EXPECT_EQ(speedCause[0].Get("cause").AsString(), "NoValueInColumn");

    // The longest scalars follow the same counted zero: present at 0 beside their columns, with no reason.
    ASSERT_NE(metrics.Find("longestMs"), nullptr);
    EXPECT_TRUE(metrics.Get("longestMs").IsNumber());
    EXPECT_EQ(metrics.Get("longestMs").AsDouble(), 0.0);
    ASSERT_NE(metrics.Find("longestWorkMs"), nullptr);
    EXPECT_TRUE(metrics.Get("longestWorkMs").IsNumber());
    EXPECT_EQ(metrics.Get("longestWorkMs").AsDouble(), 0.0);
    EXPECT_EQ(unavailable.Find("longestMs"), nullptr);
    EXPECT_EQ(unavailable.Find("longestWorkMs"), nullptr);

    const auto& noWaitsMetrics = rows[2].Get("raw").Get("metrics");
    const auto& noWaitsReasons = rows[2].Get("raw").Get("unavailable");
    ASSERT_NE(noWaitsMetrics.Find("longestMs"), nullptr);
    EXPECT_TRUE(noWaitsMetrics.Get("longestMs").IsNumber());
    EXPECT_EQ(noWaitsMetrics.Get("longestMs").AsDouble(), 0.0);
    EXPECT_EQ(noWaitsReasons.Find("longestMs"), nullptr);
    ASSERT_NE(noWaitsMetrics.Find("longestWorkMs"), nullptr);
    EXPECT_TRUE(noWaitsMetrics.Get("longestWorkMs").IsNull());
    EXPECT_EQ(noWaitsReasons.Get("longestWorkMs").AsString(), "RendererDoesNotTellWaits");

    const auto& absentMetrics = rows[3].Get("raw").Get("metrics");
    const auto& absentReasons = rows[3].Get("raw").Get("unavailable");
    for (const auto* key : {"longestMs", "longestWorkMs"}) {
      SCOPED_TRACE(key);
      ASSERT_NE(absentMetrics.Find(key), nullptr);
      EXPECT_TRUE(absentMetrics.Get(key).IsNull());
      EXPECT_EQ(absentReasons.Get(key).AsString(), "NoFrameInWindow");
    }
    EXPECT_EQ(rows.back().Get("status").AsString(), "complete");
  }

  TEST_F(
    PerformanceRecordingFileTest,
    AnUncleanStopEndsTheFileUncleanWithItsCause
  )
  {
    // The writer stands before its open (the seam) while the producer hands over a sample and then closes without
    // its final one. The file then holds the sample, ends unclean at the missing sample's sequence, and says why.
    std::binary_semaphore writerHeld{0};
    std::binary_semaphore releaseWriter{0};
    auto recording = std::make_unique<::moho::perfpanel::PerformanceRecording>(mPath, RecordingBuild{}, [&] {
      writerHeld.release();
      releaseWriter.acquire();
    });
    Reading reading;
    reading.fps = 30.0;
    const bool submitted = recording->Submit(reading, {});
    const bool writerReachedSeam = WaitForWriterAtSeamOrFinished(*recording, writerHeld);
    const bool openedBeforeRelease = std::filesystem::exists(mPath);
    recording->StopUnclean({RecordingFileFailure::Collection, 0, {}});
    releaseWriter.release();
    recording->Finish();

    EXPECT_TRUE(submitted);
    EXPECT_TRUE(writerReachedSeam) << "the writer reached its seam";
    EXPECT_FALSE(openedBeforeRelease) << "the writer stands before the real open";

    const auto error = recording->Error();
    ASSERT_TRUE(error.has_value());
    EXPECT_EQ(error->cause, RecordingFileFailure::Collection);
    EXPECT_EQ(error->sequence, 2u);
    const auto rowsResult = InspectRows(mPath);
    ASSERT_TRUE(rowsResult) << rowsResult.error();
    const auto& rows = *rowsResult;
    ASSERT_EQ(rows.size(), 3U);
    EXPECT_EQ(rows[1].Get("sequence").AsString(), "1");
    EXPECT_EQ(rows.back().Get("status").AsString(), "interrupted");
    EXPECT_EQ(rows.back().Get("samples").AsInt(), 1);
    EXPECT_EQ(rows.back().Get("lastSequence").AsInt(), 2);
    EXPECT_EQ(rows.back().Get("missingSamples").AsInt(), 1);
  }

  TEST_F(
    PerformanceRecordingFileTest,
    ACleanStopStillEndsTheFileClean
  )
  {
    // The same held writer, closed the ordinary way: the end is clean and no cause stands.
    std::binary_semaphore writerHeld{0};
    std::binary_semaphore releaseWriter{0};
    auto recording = std::make_unique<::moho::perfpanel::PerformanceRecording>(mPath, RecordingBuild{}, [&] {
      writerHeld.release();
      releaseWriter.acquire();
    });
    const bool submitted = recording->Submit(Reading{}, {});
    const bool writerReachedSeam = WaitForWriterAtSeamOrFinished(*recording, writerHeld);
    const bool openedBeforeRelease = std::filesystem::exists(mPath);
    recording->Stop();
    releaseWriter.release();
    recording->Finish();

    EXPECT_TRUE(submitted);
    EXPECT_TRUE(writerReachedSeam) << "the writer reached its seam";
    EXPECT_FALSE(openedBeforeRelease) << "the writer stands before the real open";
    EXPECT_FALSE(recording->Error().has_value());
    const auto rowsResult = InspectRows(mPath);
    ASSERT_TRUE(rowsResult) << rowsResult.error();
    const auto& rows = *rowsResult;
    ASSERT_EQ(rows.size(), 3U);
    EXPECT_EQ(rows.back().Get("status").AsString(), "complete");
    EXPECT_EQ(rows.back().Get("samples").AsInt(), 1);
    EXPECT_EQ(rows.back().Get("lastSequence").AsInt(), 1);
    EXPECT_EQ(rows.back().Get("missingSamples").AsInt(), 0);
  }

  TEST_F(
    PerformanceRecordingFileTest,
    AFullHandoffRetainsEightOrderedSamplesAndRefusesTheNinth
  )
  {
    // Held before the real open, the producer fills all eight handoff slots with distinct readings and is refused a
    // ninth. Every result is collected and the writer is released before any assertion below, so a fatal check
    // cannot strand the writer thread. Released, the writer drains the eight handed over in order and ends the
    // file unclean at the refused sample's sequence, keeping the refusal as its error.
    std::binary_semaphore writerHeld{0};
    std::binary_semaphore releaseWriter{0};
    auto recording = std::make_unique<::moho::perfpanel::PerformanceRecording>(mPath, RecordingBuild{}, [&] {
      writerHeld.release();
      releaseWriter.acquire();
    });
    const bool writerReachedSeam = WaitForWriterAtSeamOrFinished(*recording, writerHeld);
    std::array<bool, 9> accepted{};
    for (std::size_t index = 0; index < accepted.size(); ++index) {
      Reading reading;
      reading.fps = static_cast<double>(index + 1);
      accepted[index] = recording->Submit(reading, {});
    }
    const bool openedBeforeRelease = std::filesystem::exists(mPath);
    releaseWriter.release();
    recording->Finish();

    EXPECT_TRUE(writerReachedSeam) << "the writer reached its seam";
    EXPECT_FALSE(openedBeforeRelease) << "the writer stood before the real open while the handoff filled";
    for (std::size_t index = 0; index < 8; ++index) {
      SCOPED_TRACE(index + 1);
      EXPECT_TRUE(accepted[index]);
    }
    EXPECT_FALSE(accepted[8]) << "the ninth sample finds the eight-slot handoff full";

    const auto error = recording->Error();
    ASSERT_TRUE(error.has_value());
    EXPECT_EQ(error->cause, RecordingFileFailure::QueueFull);
    EXPECT_EQ(error->sequence, 9u);

    const auto rowsResult = InspectRows(mPath);
    ASSERT_TRUE(rowsResult) << rowsResult.error();
    const auto& rows = *rowsResult;
    ASSERT_EQ(rows.size(), 10U);
    for (std::size_t index = 0; index < 8; ++index) {
      SCOPED_TRACE(index + 1);
      EXPECT_EQ(rows[index + 1].Get("type").AsString(), "sample");
      EXPECT_EQ(rows[index + 1].Get("sequence").AsString(), std::to_string(index + 1));
      EXPECT_DOUBLE_EQ(rows[index + 1].Get("raw").Get("metrics").Get("fps").AsDouble(), static_cast<double>(index + 1));
    }
    EXPECT_EQ(rows.back().Get("status").AsString(), "interrupted");
    EXPECT_EQ(rows.back().Get("samples").AsInt(), 8);
    EXPECT_EQ(rows.back().Get("lastSequence").AsInt(), 9);
    EXPECT_EQ(rows.back().Get("missingSamples").AsInt(), 1);
    EXPECT_EQ(rows.back().Get("gaps")[0].Get("from").AsInt(), 9);
  }

  // The cadence is judged only by the times handed to the schedule, never by a clock. One discriminator per
  // fault class: an invalid rate parsed, a drain early or off the half-second boundary, a drain coupled to
  // collecting, state advanced by planning or by an attempt that did not drain, and a terminal, reset or
  // restart that does not begin again at its rate.
  TEST(
    PerformanceRecordingSchedule,
    RatesRunFromOneToOneHundredOnly
  )
  {
    EXPECT_EQ(RecordingSampleRate::kFullPercent, 100U);
    EXPECT_EQ(RecordingSampleRate{}.Percent(), 100U);

    for (std::uint32_t percent = 1; percent <= RecordingSampleRate::kFullPercent; ++percent) {
      SCOPED_TRACE(percent);
      const auto rate = RecordingSampleRate::ParsePercent(std::to_string(static_cast<unsigned long long>(percent)));
      ASSERT_TRUE(rate.has_value());
      EXPECT_EQ(rate->Percent(), percent);
    }
    const std::array<std::pair<const char*, unsigned>, 3> paddedRates{{
      {"0001", 1U},
      {"0100", 100U},
      {"000000000000000000000100", 100U},
    }};
    for (const auto& [text, percent] : paddedRates) {
      SCOPED_TRACE(text);
      const auto rate = RecordingSampleRate::ParsePercent(text);
      ASSERT_TRUE(rate.has_value());
      EXPECT_EQ(rate->Percent(), percent);
    }
    for (const char* const text : {
           "",
           "0",
           "00",
           "101",
           "1000",
           "999999999999999999999999999999",
           " 1",
           "1 ",
           "+1",
           "-1",
           "1%",
           "1.0",
           "1e2",
           "a",
           "1a",
         }) {
      SCOPED_TRACE(text);
      EXPECT_FALSE(RecordingSampleRate::ParsePercent(text).has_value());
    }
  }

  TEST(
    PerformanceRecordingSchedule,
    BoundaryDrainIsIndependentAndAdvancesOnlyOnADrain
  )
  {
    RecordingSampleSchedule full;
    full.Restart(Ms(10'000));
    ExpectDecision(full.Plan(Ms(10'000)), true, true);
    ExpectDecision(PlanAndComplete(full, Ms(10'000)), true, true);
    ExpectDecision(full.Plan(Ms(10'250)), false, false);
    ExpectDecision(full.Plan(Ms(10'499)), false, false);
    ExpectDecision(full.Plan(Ms(10'500)), true, true);
    ExpectDecision(full.Plan(Ms(10'500)), true, true);
    ExpectDecision(PlanAndComplete(full, Ms(10'500)), true, true);
    ExpectDecision(full.Plan(Ms(10'999)), false, false);
    ExpectDecision(PlanAndComplete(full, Ms(11'000)), true, true);

    const auto half = RecordingSampleRate::ParsePercent("50");
    ASSERT_TRUE(half.has_value());
    RecordingSampleSchedule halved;
    halved.Reset(*half);
    halved.Restart(0);
    ExpectDecision(PlanAndComplete(halved, 0), true, true);
    ExpectDecision(PlanAndComplete(halved, Ms(500)), true, false);
    ExpectDecision(halved.Plan(Ms(750)), false, false);

    halved.CompleteAttempt({});
    halved.CompleteAttempt({false, true});
    ExpectDecision(halved.Plan(Ms(750)), false, false);
    ExpectDecision(PlanAndComplete(halved, Ms(1'000)), true, true);
  }

  TEST(
    PerformanceRecordingSchedule,
    TerminalResetAndRestartBeginAgain
  )
  {
    const auto quarter = RecordingSampleRate::ParsePercent("25");
    ASSERT_TRUE(quarter.has_value());
    RecordingSampleSchedule schedule;
    schedule.Reset(*quarter);
    schedule.Restart(Ms(10'000));
    ExpectDecision(PlanAndComplete(schedule, Ms(10'000)), true, true);
    ExpectDecision(schedule.Plan(Ms(10'250)), false, false);
    const auto terminal = schedule.Plan(Ms(10'250), true);
    ExpectDecision(terminal, true, true);
    EXPECT_TRUE(terminal.terminal);
    ExpectDecision(schedule.Plan(Ms(10'250)), false, false);
    ExpectDecision(PlanAndComplete(schedule, Ms(10'250), true), true, true);
    ExpectDecision(schedule.Plan(Ms(10'250)), false, false);
    ExpectDecision(PlanAndComplete(schedule, Ms(10'500)), true, false);
    ExpectDecision(PlanAndComplete(schedule, Ms(11'000)), true, false);
    ExpectDecision(PlanAndComplete(schedule, Ms(11'500)), true, false);
    ExpectDecision(PlanAndComplete(schedule, Ms(12'000)), true, true);

    const auto half = RecordingSampleRate::ParsePercent("50");
    ASSERT_TRUE(half.has_value());
    schedule.Reset(*half);
    schedule.Restart(Ms(20'000));
    ExpectDecision(PlanAndComplete(schedule, Ms(20'000)), true, true);
    ExpectDecision(PlanAndComplete(schedule, Ms(20'500)), true, false);

    schedule.Reset();
    schedule.Restart(Ms(20'500));
    ExpectDecision(PlanAndComplete(schedule, Ms(20'500)), true, true);
    ExpectDecision(PlanAndComplete(schedule, Ms(21'000)), true, true);

    schedule.Reset(*half);
    schedule.Restart(Ms(30'000));
    ExpectDecision(PlanAndComplete(schedule, Ms(30'000)), true, true);
    ExpectDecision(PlanAndComplete(schedule, Ms(30'500)), true, false);
    schedule.Restart(Ms(30'500));
    ExpectDecision(schedule.Plan(Ms(30'500)), true, true);
    ExpectDecision(PlanAndComplete(schedule, Ms(30'500)), true, true);
    ExpectDecision(PlanAndComplete(schedule, Ms(31'000)), true, false);
    ExpectDecision(PlanAndComplete(schedule, Ms(31'500)), true, true);
  }

  TEST(
    PerformanceRecordingSchedule,
    EveryRateDrainsByHalfSecondAndCollectsOnAccumulatedPercent
  )
  {
    for (std::uint32_t percent = 1; percent <= RecordingSampleRate::kFullPercent; ++percent) {
      SCOPED_TRACE(percent);
      const auto rate = RecordingSampleRate::ParsePercent(std::to_string(static_cast<unsigned long long>(percent)));
      ASSERT_TRUE(rate.has_value());
      RecordingSampleSchedule schedule;
      schedule.Reset(*rate);
      schedule.Restart(0);

      for (std::size_t drain = 0; drain < 250; ++drain) {
        SCOPED_TRACE(drain);
        const std::int64_t now = Ms(static_cast<std::int64_t>(drain) * 500);
        const bool collect = drain == 0 ||
          drain * percent / RecordingSampleRate::kFullPercent >
            (drain - 1) * percent / RecordingSampleRate::kFullPercent;
        const auto decision = schedule.Plan(now);
        ExpectDecision(decision, true, collect);
        schedule.CompleteAttempt(decision);
        ExpectDecision(schedule.Plan(now + Ms(250)), false, false);
      }
    }
  }

  TEST(
    PerformanceRecordingSchedule,
    LatePassTakesItsOwnIntervalAndTheNextStartDoesNotMove
  )
  {
    RecordingSampleSchedule schedule;
    schedule.Restart(0);
    ExpectDecision(PlanAndComplete(schedule, 0), true, true);
    ExpectDecision(PlanAndComplete(schedule, Ms(510)), true, true);
    ExpectDecision(schedule.Plan(Ms(999)), false, false);
    ExpectDecision(schedule.Plan(Ms(1'000)), true, true);
    ExpectDecision(PlanAndComplete(schedule, Ms(1'000)), true, true);
    ExpectDecision(schedule.Plan(Ms(1'499)), false, false);
    ExpectDecision(PlanAndComplete(schedule, Ms(1'501)), true, true);
    ExpectDecision(schedule.Plan(Ms(1'999)), false, false);
    ExpectDecision(schedule.Plan(Ms(2'000)), true, true);
  }

  TEST(
    PerformanceRecordingSchedule,
    GridStartsAtTheBindNotAtTheFirstLatePass
  )
  {
    RecordingSampleSchedule schedule;
    schedule.Restart(0);
    ExpectDecision(PlanAndComplete(schedule, Ms(700)), true, true);
    ExpectDecision(schedule.Plan(Ms(900)), false, false);
    ExpectDecision(schedule.Plan(Ms(1'000)), true, true);
    ExpectDecision(PlanAndComplete(schedule, Ms(1'000)), true, true);
    ExpectDecision(schedule.Plan(Ms(1'490)), false, false);
  }

  TEST(
    PerformanceRecordingSchedule,
    SkippedIntervalsOfferOnceAndAdvanceTheRateOnce
  )
  {
    const auto half = RecordingSampleRate::ParsePercent("50");
    ASSERT_TRUE(half.has_value());
    RecordingSampleSchedule schedule;
    schedule.Reset(*half);
    schedule.Restart(0);
    ExpectDecision(PlanAndComplete(schedule, 0), true, true);
    ExpectDecision(PlanAndComplete(schedule, Ms(1'600)), true, false);
    ExpectDecision(schedule.Plan(Ms(1'600)), false, false);
    ExpectDecision(schedule.Plan(Ms(1'900)), false, false);
    ExpectDecision(PlanAndComplete(schedule, Ms(2'000)), true, true);
    ExpectDecision(schedule.Plan(Ms(2'400)), false, false);
  }

  TEST(
    PerformanceRecordingSchedule,
    PurePlansOfferOnceAndOneAttemptConsumesTheInterval
  )
  {
    const auto half = RecordingSampleRate::ParsePercent("50");
    ASSERT_TRUE(half.has_value());
    RecordingSampleSchedule schedule;
    schedule.Reset(*half);
    schedule.Restart(Ms(5'000));
    const auto planned = schedule.Plan(Ms(5'000));
    ExpectDecision(planned, true, true);
    ExpectDecision(schedule.Plan(Ms(5'000)), true, true);
    ExpectDecision(schedule.Plan(Ms(5'250)), true, true);
    schedule.CompleteAttempt(planned);
    ExpectDecision(schedule.Plan(Ms(5'000)), false, false);
    schedule.CompleteAttempt(planned);
    ExpectDecision(PlanAndComplete(schedule, Ms(5'500)), true, false);
  }

  TEST(
    PerformanceRecordingSchedule,
    RestartRebindsTheGridAndTheRate
  )
  {
    const auto half = RecordingSampleRate::ParsePercent("50");
    ASSERT_TRUE(half.has_value());
    RecordingSampleSchedule schedule;
    schedule.Reset(*half);
    schedule.Restart(Ms(100'000));
    ExpectDecision(PlanAndComplete(schedule, Ms(100'000)), true, true);
    ExpectDecision(PlanAndComplete(schedule, Ms(100'500)), true, false);
    schedule.Restart(Ms(200'000));
    ExpectDecision(schedule.Plan(Ms(200'000)), true, true);
    ExpectDecision(PlanAndComplete(schedule, Ms(200'000)), true, true);
    ExpectDecision(schedule.Plan(Ms(200'250)), false, false);
    ExpectDecision(PlanAndComplete(schedule, Ms(200'500)), true, false);
  }

  TEST(
    PerformanceRecordingSchedule,
    UnboundScheduleOffersNothingAndCompletionBindsNothing
  )
  {
    const auto half = RecordingSampleRate::ParsePercent("50");
    ASSERT_TRUE(half.has_value());
    RecordingSampleSchedule schedule;
    schedule.Reset(*half);

    // Armed by the UI is not bound: no scheduled offer and no terminal offer is due, and completing
    // a forged offer cannot bind the schedule behind the session adapter's back.
    ExpectOffer(schedule.Plan(Ms(5'000)), false, false, false, -1, 0);
    ExpectOffer(schedule.Plan(Ms(5'000), true), false, false, false, -1, 0);
    schedule.CompleteAttempt({true, true, false, 0, Ms(5'000)});
    ExpectOffer(schedule.Plan(Ms(5'000)), false, false, false, -1, 0);
    ExpectOffer(schedule.Plan(Ms(5'000), true), false, false, false, -1, 0);

    schedule.Restart(Ms(5'000));
    ExpectOffer(schedule.Plan(Ms(5'000)), true, true, false, 0, Ms(5'000));
  }

  TEST(
    PerformanceRecordingSchedule,
    ExactBoundariesAtANonzeroBindTurnOnOneNanosecond
  )
  {
    // A bind far from the steady epoch, where counting elapsed in binary64 seconds rounds the
    // half-second boundary away: 499'999'999 ns is still the old interval, 500'000'000 ns is the
    // next, on each of the first two boundaries, and one tick before the bind is nothing.
    constexpr std::int64_t bind = 4'095'500'000'022;

    RecordingSampleSchedule fresh;
    fresh.Restart(bind);
    ExpectOffer(fresh.Plan(bind - 1), false, false, false, -1, 0);
    ExpectOffer(fresh.Plan(bind), true, true, false, 0, bind);
    ExpectOffer(PlanAndComplete(fresh, bind + 499'999'999), true, true, false, 0, bind + 499'999'999);
    ExpectOffer(fresh.Plan(bind + 499'999'999), false, false, false, -1, 0);
    ExpectOffer(fresh.Plan(bind + 500'000'000), true, true, false, 1, bind + 500'000'000);

    RecordingSampleSchedule schedule;
    schedule.Restart(bind);
    ExpectOffer(PlanAndComplete(schedule, bind), true, true, false, 0, bind);
    ExpectOffer(schedule.Plan(bind + 499'999'999), false, false, false, -1, 0);
    ExpectOffer(PlanAndComplete(schedule, bind + 500'000'000), true, true, false, 1, bind + 500'000'000);
    ExpectOffer(schedule.Plan(bind + 999'999'999), false, false, false, -1, 0);
    ExpectOffer(schedule.Plan(bind + 1'000'000'000), true, true, false, 2, bind + 1'000'000'000);
  }

  TEST(
    PerformanceRecordingSchedule,
    CollectionCrossingTheBoundaryCompletesThePlannedIntervalOnly
  )
  {
    const auto half = RecordingSampleRate::ParsePercent("50");
    ASSERT_TRUE(half.has_value());
    RecordingSampleSchedule schedule;
    schedule.Reset(*half);
    schedule.Restart(Ms(2'000));

    const auto planned = schedule.Plan(Ms(2'490));
    ExpectOffer(planned, true, true, false, 0, Ms(2'490));

    // Collection runs past the 500 ms boundary and finishes at 2'510 ms. Completing the offer
    // consumes interval 0, the interval it carries, and leaves interval 1 due at its own pass,
    // with the rate advanced by the one planned attempt only.
    schedule.CompleteAttempt(planned);
    ExpectOffer(schedule.Plan(Ms(2'490)), false, false, false, -1, 0);
    ExpectOffer(PlanAndComplete(schedule, Ms(2'510)), true, false, false, 1, Ms(2'510));
    ExpectOffer(schedule.Plan(Ms(2'999)), false, false, false, -1, 0);
    ExpectOffer(PlanAndComplete(schedule, Ms(3'000)), true, true, false, 2, Ms(3'000));
  }

  TEST(
    PerformanceRecordingSchedule,
    TerminalInAFreshIntervalConsumesNeitherIntervalNorRate
  )
  {
    const auto half = RecordingSampleRate::ParsePercent("50");
    ASSERT_TRUE(half.has_value());
    RecordingSampleSchedule schedule;
    schedule.Reset(*half);
    schedule.Restart(Ms(4'000));
    ExpectOffer(PlanAndComplete(schedule, Ms(4'000)), true, true, false, 0, Ms(4'000));

    // The terminal pass stands in fresh interval 1. Taking it leaves that interval due and the
    // rate where the first scheduled attempt left it.
    ExpectOffer(schedule.Plan(Ms(4'700), true), true, true, true, -1, Ms(4'700));
    schedule.CompleteAttempt(schedule.Plan(Ms(4'700), true));
    ExpectOffer(PlanAndComplete(schedule, Ms(4'700)), true, false, false, 1, Ms(4'700));
    ExpectOffer(schedule.Plan(Ms(4'999)), false, false, false, -1, 0);

    // A terminal pass in the now-consumed interval 1 is still due, and changes nothing after it.
    ExpectOffer(schedule.Plan(Ms(4'700), true), true, true, true, -1, Ms(4'700));
    schedule.CompleteAttempt(schedule.Plan(Ms(4'700), true));
    ExpectOffer(PlanAndComplete(schedule, Ms(5'000)), true, true, false, 2, Ms(5'000));
  }

  TEST(
    PerformanceRecordingSchedule,
    LateFirstPassTakesItsBindRelativeIntervalOnce
  )
  {
    RecordingSampleSchedule schedule;
    schedule.Restart(Ms(6'000));
    ExpectOffer(PlanAndComplete(schedule, Ms(6'700)), true, true, false, 1, Ms(6'700));
    ExpectOffer(schedule.Plan(Ms(6'999)), false, false, false, -1, 0);
    ExpectOffer(schedule.Plan(Ms(7'000)), true, true, false, 2, Ms(7'000));
  }

  TEST(
    PerformanceRecordingSchedule,
    UnevenPassesAtRate33MatchTheHandTable
  )
  {
    // Hand table from the contract's grid and rate rule (n counting scheduled attempts since the
    // bind, coalesced intervals not counted): collect when n = 1, or floor((n-1)*33/100) exceeds
    // floor((n-2)*33/100) -- n = 1 and 5 collect, n = 6 and 7 do not, n = 8 collects again.
    // Passes at 1'200 ms spacing visit intervals 0, 2, 4, ... and coalesce the odd ones.
    const auto rate33 = RecordingSampleRate::ParsePercent("33");
    ASSERT_TRUE(rate33.has_value());
    constexpr std::int64_t bind = 123'456'789'012;
    RecordingSampleSchedule schedule;
    schedule.Reset(*rate33);
    schedule.Restart(bind);

    struct Pass
    {
      std::int64_t offsetMs;
      bool drainTrace;
      bool collectMetrics;
      std::int64_t interval;
    };
    constexpr Pass passes[] = {
      {0, true, true, 0},
      {17, false, false, -1},
      {499, false, false, -1},
      {500, true, false, 1},
      {501, false, false, -1},
      {1'200, true, false, 2},
      {2'400, true, false, 4},
      {2'500, true, true, 5},
      {2'600, false, false, -1},
      {10'000, true, false, 20},
      {100'500, true, false, 201},
      {101'000, true, true, 202},
    };
    for (const Pass pass : passes) {
      SCOPED_TRACE(pass.offsetMs);
      const std::int64_t now = bind + Ms(pass.offsetMs);
      const auto planned = schedule.Plan(now);
      ExpectOffer(planned, pass.drainTrace, pass.collectMetrics, false, pass.interval, pass.drainTrace ? now : 0);
      // A plan is pure: asking again at the same reading offers the same interval and moment.
      ExpectOffer(
        schedule.Plan(now), pass.drainTrace, pass.collectMetrics, false, pass.interval, pass.drainTrace ? now : 0
      );
      if (planned.drainTrace) {
        schedule.CompleteAttempt(planned);
        ExpectOffer(schedule.Plan(now), false, false, false, -1, 0);
      }
    }
  }

  TEST(
    PerformanceRecordingSchedule,
    SlowPassesAtRate1CollectOnlyTheFirstAttempt
  )
  {
    // A pass every 1'200 ms at 1 %: dues fall in intervals 0, 2, 4, 6, 8 and only the first
    // scheduled attempt collects, as floor((n-1)/100) stays 0 through n = 5.
    const auto rate1 = RecordingSampleRate::ParsePercent("1");
    ASSERT_TRUE(rate1.has_value());
    RecordingSampleSchedule schedule;
    schedule.Reset(*rate1);
    schedule.Restart(Ms(8'000));

    const auto first = PlanAndComplete(schedule, Ms(8'000));
    ExpectOffer(first, true, true, false, 0, Ms(8'000));
    for (const std::int64_t offsetMs : {1'200, 2'400, 3'600, 4'800}) {
      SCOPED_TRACE(offsetMs);
      const auto decision = PlanAndComplete(schedule, Ms(8'000) + Ms(offsetMs));
      ExpectOffer(decision, true, false, false, offsetMs / 500, Ms(8'000) + Ms(offsetMs));
    }
  }

#if SCFA_PLATFORM_POSIX && GTEST_HAS_DEATH_TEST
  TEST_F(
    PerformanceRecordingFileTest,
    AFileSizeLimitReportsTheFirstUnwrittenSequence
  )
  {
    EXPECT_EXIT(
      {
        auto writer = PerformanceRecordingFile::Open(mPath);
        if (!writer || !writer->Append(1, {}, {})) {
          std::_Exit(2);
        }
        const auto current = static_cast<rlim_t>(std::filesystem::file_size(mPath));
        rlimit limit{};
        limit.rlim_cur = current + 12;
        limit.rlim_max = current + 12;
        if (std::signal(SIGXFSZ, SIG_IGN) == SIG_ERR || setrlimit(RLIMIT_FSIZE, &limit) != 0) {
          std::_Exit(3);
        }
        const auto append = writer->Append(2, {}, {});
        std::_Exit(
          !append && append.error().cause == RecordingFileFailure::Write && append.error().sequence == 2 ? 0 : 4
        );
      },
      testing::ExitedWithCode(0),
      ""
    );
    const auto readingResult = InspectRows(mPath);
    ASSERT_TRUE(readingResult) << readingResult.error();
    const auto& reading = *readingResult;
    ASSERT_EQ(reading.size(), 3U);
    EXPECT_EQ(reading.back().Get("status").AsString(), "partial-tail");
    EXPECT_EQ(reading.back().Get("samples").AsInt(), 1);
  }
#endif

  namespace
  {
    const std::filesystem::path kPublished =
      std::filesystem::path(SCFA_SOURCE_DIR) / "tests/performance_recording/published";

    /** A game on a server with a number in each field, and no number twice where the type allows it. */
    Reading EveryNumber()
    {
      Reading reading;
      reading.fps = 101.5;
      reading.fpsLow = 102.5;
      reading.displayedFps = 103.5;
      reading.speed = 1.25;
      reading.speedTarget = 1.5;
      reading.inGame = reading.paused = reading.over = true;
      reading.cpuShare = 0.125;
      reading.cpuCores = 2.5;
      reading.cores = 16;
      reading.othersShare = 0.25;
      reading.allShare = 0.375;
      reading.processors = {0.0625, 0.1875};
      reading.gpuShare = 0.5;
      reading.gpuMs = 6.5;
      reading.memory = 1'001;
      reading.memoryTotal = 1'002;
      reading.videoMemory = 1'003;
      reading.videoMemoryTotal = 1'004;
      reading.limit = Limit::Gpu;
      reading.frameLimit = 144.5;
      reading.frameMs = 9.25;
      reading.workMs = 7.25;
      reading.limitWaitMs = 1.125;
      reading.displayWaitMs = 2.125;
      reading.cardWaitMs = 3.125;
      reading.longestMs = 33.5;
      reading.longest = {33.5F, std::nullopt, 12.5F};
      reading.longestWork = {31.5F, std::nullopt, 11.5F};
      reading.longestWorkMs = 31.5;
      reading.speeds = {0.75F, std::nullopt, 0.875F};
      reading.usageObserved = reading.usageIntervalObserved = reading.frameInWindow = true;
      auto& scene = reading.scene;
      scene.width = 1'920;
      scene.height = 1'080;
      scene.worldShare = 0.625;
      scene.drawCalls = 2'001;
      scene.triangles = 2'002;
      scene.drawsObserved = scene.vsync = true;
      scene.renderer = "a-renderer";
      scene.ticks = {{.age = 0.25F, .ms = 11.75F}, {.age = 1.75F, .ms = 13.25F}};
      scene.kinds = {{.name = "a-kind", .members = {0, 2}}, {.name = "b-kind", .members = {1, 3}}};
      scene.players = {
        {.name = "a-player",
         .speed = 0.9375,
         .pingMs = 41.5,
         .lossPercent = 1.5,
         .relayed = true,
         .steam = true,
         .behind = 3,
         .resends = 3'001,
         .linked = true},
        {.name = "b-player", .here = true},
      };
      scene.server = ServerLink{
        .pingMs = 18.5,
        .lossPercent = 0.5625,
        .reconnects = 2,
        .lateViews = 4'001,
        .late95Ms = 44.5,
        .madeUp = 4'002,
        .missing = 4'003,
        .waitedSeconds = 1.375,
        .catchUps = 4'004,
        .predicts = true,
        .corrections = 4'005,
        .correctionMean = 0.6875,
        .lanes = {{.name = "a-lane", .bytesPerSecond = 4'006.5}, {.name = "b-lane", .bytesPerSecond = 4'007.5}},
        .linkObserved = true,
        .latenessObserved = true,
      };
      auto& net = scene.net;
      net.columns = {
        {.pingMs = 21.5F, .steps = 3.5F, .waited = true, .stepsObserved = true},
        {.pingMs = 22.5F, .steps = 4.5F, .waited = false, .stepsObserved = true},
      };
      net.jitterMs = 1.625;
      net.receivedPerSecond = 5'001.5;
      net.sentPerSecond = 5'002.5;
      net.resendsPerSecond = 5'003.5;
      net.copiesPerSecond = 5'004.5;
      net.bytesPerSecond = 5'005.5;
      net.waits = 7;
      net.waitedSeconds = 8.5;
      net.waitsSince = 0.4375;
      net.waitsFor = "a-wait";
      net.jitterObserved = true;
      net.rateObserved.fill(true);
      net.last = {
        .at = 6'001.5,
        .pingMs = 23.5F,
        .sent = 6'002,
        .received = 6'003,
        .resends = 6'004,
        .copies = 6'005,
        .step = 6'006,
        .ready = 5,
        .coming = 6,
        .queued = 8,
        .paused = true,
        .wait = Wait::Answer,
        .waitsFor = "b-wait",
        .server = true,
        .depth = 9.5,
        .target = 9,
        .starved = 6'007,
        .bytes = 6'008,
      };
      return reading;
    }

    /** The same between players: here the steps and packets are counted that a server's game does not have. */
    Reading EveryNumberWithoutServer()
    {
      auto reading = EveryNumber();
      reading.scene.server.reset();
      reading.scene.net.waitsFor = "a-player";
      reading.scene.net.last.server = false;
      reading.scene.net.last.simulatedHere = true;
      reading.scene.net.last.waitsFor = "b-player";
      reading.scene.net.last.wait = Wait::Data;
      reading.limit = Limit::Display;
      return reading;
    }

    /** Writes the published recording: the two above, and a sample in which every number is missing. */
    void WritePublished(
      const std::filesystem::path& path
    )
    {
      auto writer = PerformanceRecordingFile::Open(
        path,
        {
          .engineCommit = "a-commit",
          .engineBuild = "a-build",
          .engineDirty = true,
          .dataVersion = 3'701,
          .logicalProcessors = 24,
          .metricsSamplePercent = 50,
          .graphics =
            RecordingBuild::Graphics{"an-api", "an-adapter", "a-driver", "a-level", "a-chain", 71, 72, 73, 74, true},
        }
      );
      ASSERT_TRUE(writer.has_value());
      const RecordingPosition position{
        .elapsedNs = 123'456'789,
        .session = 81,
        .replaySegment = 82,
        .gameTick = 913,
        .presentSerial = 83,
        .replay = RecordingPosition::Replay{"a-replay", "a-source", "an-id", std::string("a-companion")},
        .gameVersion = 84,
        .playingReplay = true,
      };
      ASSERT_TRUE(writer->Append(1, EveryNumber(), position));
      ASSERT_TRUE(writer->Append(2, EveryNumberWithoutServer(), position));
      ASSERT_TRUE(writer->Append(3, {}, {}));
      ASSERT_TRUE(writer->Finish(3));
    }

    /** Each fact of `published` stands in `read` unchanged. A newer reader may tell more beside it. */
    void ExpectKept(
      const JsonValue& read,
      const JsonValue& published
    )
    {
      ASSERT_EQ(read.GetKind(), published.GetKind());
      if (published.IsObject()) {
        for (const auto& [key, value] : published.Members()) {
          SCOPED_TRACE(key);
          ASSERT_NE(read.Find(key), nullptr);
          ExpectKept(read.Get(key), value);
        }
      } else if (published.IsArray()) {
        ASSERT_EQ(read.Size(), published.Size());
        for (std::size_t i = 0; i < published.Size(); ++i) {
          SCOPED_TRACE(i);
          ExpectKept(read[i], published[i]);
        }
      } else {
        ExpectSameReading(read, published);
      }
    }

    /** Counts for each field of a sample, named by its path, how often it tells more than nothing. */
    void CountTold(
      const JsonValue& value,
      const std::string& path,
      std::map<std::string, int>& told
    )
    {
      if (value.IsObject()) {
        ++told[path]; // where a sample without it has null
        for (const auto& [key, member] : value.Members()) {
          CountTold(member, path + "." + key, told);
        }
      } else if (value.IsArray()) {
        for (std::size_t i = 0; i < value.Size(); ++i) {
          CountTold(value[i], path, told);
        }
      } else {
        told[path] += (value.IsNumber() && value.AsDouble() != 0) || (value.IsBool() && value.AsBool()) ||
          (value.IsString() && !value.AsString().empty());
      }
    }

    std::vector<JsonValue> PublishedRows()
    {
      std::ifstream input(kPublished / "PR01.jsonl", std::ios::binary);
      std::vector<JsonValue> rows;
      for (std::string line; std::getline(input, line);) {
        auto row = ParseJson(line);
        EXPECT_TRUE(row.has_value());
        rows.push_back(std::move(*row));
      }
      return rows;
    }
  } // namespace

  // A player keeps recordings for years, and the next version has to read them. These bytes were written once by the
  // version that published the format and are never made again. Red: the change to PerformanceRecording.fbs moved,
  // renamed or changed a field or a number that lies in the recordings of players. Append it at the end instead.
  TEST_F(
    PerformanceRecordingFileTest,
    APublishedRecordingReadsAsOnTheDayItWasMade
  )
  {
    const auto published = PublishedRows();
    ASSERT_EQ(published.size(), 5U);
    const auto kept = InspectRows(kPublished / "PR01.scfaperf");
    ASSERT_TRUE(kept) << kept.error();
    ASSERT_EQ(kept->size(), published.size());
    // The same facts through the writer of today.
    WritePublished(mPath);
    const auto today = InspectRows(mPath);
    ASSERT_TRUE(today) << today.error();
    ASSERT_EQ(today->size(), published.size());
    for (std::size_t i = 0; i < published.size(); ++i) {
      SCOPED_TRACE(i);
      ExpectKept((*kept)[i], published[i]);
      ExpectKept((*today)[i], published[i]);
    }
  }

  // Red: a field was appended to the format, and no published recording holds it yet, so nothing would notice when it
  // is moved later. Give it a number in EveryNumber, and add a recording of it beside PR01.scfaperf. That one stays as
  // it is.
  TEST(
    PublishedRecordingTest,
    EachFieldHasAValueInAPublishedRecording
  )
  {
    const auto kept = InspectRows(kPublished / "PR01.scfaperf");
    ASSERT_TRUE(kept) << kept.error();
    std::map<std::string, int> told;
    for (const auto& row : *kept) {
      if (row.Get("type").AsString() == "sample") {
        CountTold(row.Get("raw").Get("position"), "position", told);
        CountTold(row.Get("raw").Get("metrics"), "metrics", told);
      }
    }
    EXPECT_GT(told.size(), 100U);
    for (const auto& [path, times] : told) {
      EXPECT_GT(times, 0) << path;
    }
  }

  // The number of a word lies in the recordings, not the word. A new word goes to the end of its list, here too.
  TEST(
    PublishedRecordingTest,
    EachWordKeepsItsNumber
  )
  {
    const auto expectWords = [](const char* const* names, const std::vector<std::string_view>& published) {
      for (const auto word : published) {
        ASSERT_NE(*names, nullptr) << word;
        EXPECT_EQ(*names++, word);
      }
      EXPECT_EQ(*names, nullptr) << "a new word: append it here";
    };
    expectWords(recording::EnumNamesLimit(), {"Unknown", "FrameLimit", "Display", "Gpu", "Cpu"});
    expectWords(recording::EnumNamesWait(), {"Nothing", "Readiness", "Data", "Answer"});
    expectWords(
      recording::EnumNamesCause(),
      {
        "Unset",
        "NoFrameInLastSecond",
        "RendererDoesNotTellWaits",
        "NoFrameInWindow",
        "NoUsageYet",
        "NoSession",
        "SystemDoesNotTell",
        "NoPictureSize",
        "DriverDoesNotSimulateHere",
        "ThisComputer",
        "ClientGivesNoPing",
        "NoNativeLink",
        "NoServerSession",
        "NoCorrectionYet",
        "NativeLinksNotCounted",
        "NoNetSampleYet",
        "NoAdjacentPingPair",
        "NobodyWaitedForNow",
        "NoValueInColumn",
        "NoFrameLimit",
        "NoPaceThen",
        "NoDeviceMeasurement",
        "ValueNotFinite",
        "NoLinkPingMeasurement",
        "NoServerObservation",
        "NoRateObservation",
        "NoPacketCount",
        "NoTimePassed",
        "DisplayDoesNotTell",
        "FewerFramesThanRule",
        "NoFrameDrawnYet",
      }
    );
  }
} // namespace moho::perfpanel
