// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/telemetry/adapters/file/PerformanceRecordingFile.h"

#include <cerrno>
#include <cmath>
#include <concepts>
#include <optional>
#include <utility>
#include <vector>

#include "PerformanceRecording_generated.h"
#include "moho/telemetry/core/reading/PerformanceReadingValues.h"
#include "moho/telemetry/core/reading/ReadingAnonymization.h"
#include "moho/telemetry/format/layout/PerformanceRecordingFamily.h"
#include "moho/telemetry/format/layout/PerformanceRecordingFrameExtentAndDigest.h"
#include "moho/telemetry/format/layout/PerformanceRecordingMetricFields.h"

namespace moho::perfpanel
{
  namespace
  {
    namespace wire = recording;
    using wire::Cause;
    using Buffer = flatbuffers::FlatBufferBuilder;

    RecordingFileError Failure(
      RecordingFileFailure cause,
      std::uint64_t sequence = 0
    )
    {
      return {cause, sequence, {}};
    }

    RecordingFileError StreamFailure(
      RecordingFileFailure cause,
      std::uint64_t sequence,
      int system
    )
    {
      return {
        cause,
        sequence,
        system != 0 ? std::error_code(system, std::generic_category()) : std::make_error_code(std::io_errc::stream)
      };
    }

    template <typename T>
    std::optional<T> Known(
      T value,
      bool observed = true
    )
    {
      return observed ? std::optional{value} : std::nullopt;
    }

    template <typename T>
    bool Finite(
      T value
    )
    {
      if constexpr (std::floating_point<T>) {
        return std::isfinite(value);
      }
      return true;
    }

    template <typename T, typename StoreValue, typename StoreCause>
    void Store(
      std::optional<T> value,
      Cause cause,
      StoreValue storeValue,
      StoreCause storeCause
    )
    {
      if (value && Finite(*value)) {
        storeValue(*value);
      } else {
        storeCause(value ? Cause::ValueNotFinite : cause);
      }
    }

    Cause UsageCause(
      const Reading& reading
    )
    {
      if (!reading.usageObserved) {
        return Cause::NoUsageYet;
      }
      return reading.usageIntervalObserved ? Cause::SystemDoesNotTell : Cause::NoTimePassed;
    }

    Cause DeviceCause(
      const Reading& reading
    )
    {
      if (!reading.usageObserved) {
        return Cause::NoUsageYet;
      }
      return reading.usageIntervalObserved ? Cause::NoDeviceMeasurement : Cause::NoTimePassed;
    }

    template <typename T, typename Convert>
    auto Vector(
      Buffer& buffer,
      const std::vector<T>& source,
      Convert convert
    )
    {
      std::vector<decltype(convert(source.front()))> offsets;
      offsets.reserve(source.size());
      for (const auto& element : source) {
        offsets.push_back(convert(element));
      }
      return buffer.CreateVector(offsets);
    }

    template <typename T>
    auto Series(
      Buffer& buffer,
      const std::vector<std::optional<T>>& source,
      Cause missing
    )
    {
      return buffer.CreateVectorOfStructs<wire::SeriesValue>(source.size(), [&](std::size_t index, auto* stored) {
        const auto& value = source[index];
        if (!value) {
          *stored = wire::SeriesValue(0, missing);
        } else if (!Finite(*value)) {
          *stored = wire::SeriesValue(0, Cause::ValueNotFinite);
        } else {
          *stored = wire::SeriesValue(static_cast<double>(*value), Cause::Unset);
        }
      });
    }

    // The wire words for two enumerations of the panel, named one by one: a reordering of either source
    // enumeration changes no stored record, and a new value in either refuses to compile here.
    [[nodiscard]] wire::Wait WireWait(
      const Wait wait
    ) noexcept
    {
      switch (wait) {
      case Wait::Nothing:
        return wire::Wait::Nothing;
      case Wait::Readiness:
        return wire::Wait::Readiness;
      case Wait::Data:
        return wire::Wait::Data;
      case Wait::Answer:
        return wire::Wait::Answer;
      }
    }

    [[nodiscard]] wire::Limit WireLimit(
      const Limit limit
    ) noexcept
    {
      switch (limit) {
      case Limit::Unknown:
        return wire::Limit::Unknown;
      case Limit::FrameLimit:
        return wire::Limit::FrameLimit;
      case Limit::Display:
        return wire::Limit::Display;
      case Limit::Gpu:
        return wire::Limit::Gpu;
      case Limit::Cpu:
        return wire::Limit::Cpu;
      }
    }

    static_assert(static_cast<int>(wire::Wait::Nothing) == static_cast<int>(Wait::Nothing));
    static_assert(static_cast<int>(wire::Wait::Readiness) == static_cast<int>(Wait::Readiness));
    static_assert(static_cast<int>(wire::Wait::Data) == static_cast<int>(Wait::Data));
    static_assert(static_cast<int>(wire::Wait::Answer) == static_cast<int>(Wait::Answer));
    [[nodiscard]] std::optional<wire::SelectedBy> WireSelectedBy(
      const RecordingSelectedBy selectedBy
    ) noexcept
    {
      switch (selectedBy) {
      case RecordingSelectedBy::NotRecorded:
        return std::nullopt;
      case RecordingSelectedBy::ConsoleOverride:
        return wire::SelectedBy::ConsoleOverride;
      case RecordingSelectedBy::Replay:
        return wire::SelectedBy::Replay;
      case RecordingSelectedBy::GameData:
        return wire::SelectedBy::GameData;
      case RecordingSelectedBy::GameDataFallback:
        return wire::SelectedBy::GameDataFallback;
      case RecordingSelectedBy::NotSelectedHere:
        return wire::SelectedBy::NotSelectedHere;
      }
      return std::nullopt;
    }

    [[nodiscard]] std::optional<wire::MountedOutcome> WireMountedOutcome(
      const RecordingMountedOutcome outcome
    ) noexcept
    {
      switch (outcome) {
      case RecordingMountedOutcome::NotRecorded:
        return std::nullopt;
      case RecordingMountedOutcome::Value:
        return wire::MountedOutcome::Value;
      case RecordingMountedOutcome::NoFileSystem:
        return wire::MountedOutcome::NoFileSystem;
      case RecordingMountedOutcome::FileNotFound:
        return wire::MountedOutcome::FileNotFound;
      case RecordingMountedOutcome::FileNotReadable:
        return wire::MountedOutcome::FileNotReadable;
      case RecordingMountedOutcome::NotParseable:
        return wire::MountedOutcome::NotParseable;
      case RecordingMountedOutcome::NotReadConsoleChose:
        return wire::MountedOutcome::NotReadConsoleChose;
      case RecordingMountedOutcome::NotReadForThisMatch:
        return wire::MountedOutcome::NotReadForThisMatch;
      case RecordingMountedOutcome::NotReadYet:
        return wire::MountedOutcome::NotReadYet;
      }
      return std::nullopt;
    }

    static_assert(static_cast<int>(wire::Limit::Unknown) == static_cast<int>(Limit::Unknown));
    static_assert(static_cast<int>(wire::Limit::FrameLimit) == static_cast<int>(Limit::FrameLimit));
    static_assert(static_cast<int>(wire::Limit::Display) == static_cast<int>(Limit::Display));
    static_assert(static_cast<int>(wire::Limit::Gpu) == static_cast<int>(Limit::Gpu));
    static_assert(static_cast<int>(wire::Limit::Cpu) == static_cast<int>(Limit::Cpu));

#define STORE_METRIC(field, key, source, cause)                                                                        \
  Store(source, cause, [&](auto value) {                                                                               \
    table.add_##field(value);                                                                                          \
  }, [&](Cause missing) {                                                                                              \
    table.add_##field##_cause(missing);                                                                                \
  });

    auto WriteNetColumn(
      Buffer& buffer,
      const NetReading::Column& source
    )
    {
      wire::NetColumnBuilder table(buffer);
      SCFA_RECORDING_NET_COLUMNS_FIELDS(STORE_METRIC)
      table.add_waited(source.waited);
      return table.Finish();
    }

    auto WriteNetSample(
      Buffer& buffer,
      const NetSample& source
    )
    {
      const bool sampled = source.at > 0;
      const bool steps = sampled && source.simulatedHere;
      const bool links = steps && source.counted;
      const bool server = sampled && source.server;
      const auto stepCause = sampled ? Cause::DriverDoesNotSimulateHere : Cause::NoNetSampleYet;
      const auto nativeCause = steps ? Cause::NativeLinksNotCounted : stepCause;
      const auto serverCause = sampled ? Cause::NoServerSession : Cause::NoNetSampleYet;
      const auto waitsFor = buffer.CreateString(source.waitsFor);
      wire::NetSampleBuilder table(buffer);
      SCFA_RECORDING_NET_SAMPLE_FIELDS(STORE_METRIC)
      table.add_paused(source.paused);
      table.add_wait(WireWait(source.wait));
      table.add_waits_for(waitsFor);
      table.add_server(source.server);
      return table.Finish();
    }

    auto WriteNet(
      Buffer& buffer,
      const NetReading& source
    )
    {
      const bool sampled = source.last.at > 0;
      const auto peerRateCause = !sampled ? Cause::NoNetSampleYet
        : !source.last.simulatedHere      ? Cause::DriverDoesNotSimulateHere
        : !source.last.counted            ? Cause::NativeLinksNotCounted
                                          : Cause::NoRateObservation;
      const auto serverRateCause = !sampled ? Cause::NoNetSampleYet
        : !source.last.server               ? Cause::NoServerSession
                                            : Cause::NoRateObservation;
      const auto columns = Vector(buffer, source.columns, [&](const auto& value) {
        return WriteNetColumn(buffer, value);
      });
      const auto waitsFor = buffer.CreateString(source.waitsFor);
      const auto last = WriteNetSample(buffer, source.last);
      wire::NetReadingBuilder table(buffer);
      SCFA_RECORDING_NET_FIELDS(STORE_METRIC)
      table.add_columns(columns);
      table.add_waits_for(waitsFor);
      table.add_last(last);
      return table.Finish();
    }

    auto WriteLane(
      Buffer& buffer,
      const ServerLink::Lane& source
    )
    {
      const auto name = buffer.CreateString(source.name);
      wire::LaneBuilder table(buffer);
      SCFA_RECORDING_LANE_FIELDS(STORE_METRIC)
      table.add_name(name);
      return table.Finish();
    }

    auto WriteServer(
      Buffer& buffer,
      const ServerLink& source
    )
    {
      const auto lanes = Vector(buffer, source.lanes, [&](const auto& lane) {
        return WriteLane(buffer, lane);
      });
      wire::ServerLinkBuilder table(buffer);
      SCFA_RECORDING_SERVER_FIELDS(STORE_METRIC)
      table.add_late_views(source.lateViews);
      table.add_made_up(source.madeUp);
      table.add_missing(source.missing);
      table.add_catch_ups(source.catchUps);
      table.add_predicts(source.predicts);
      table.add_corrections(source.corrections);
      table.add_lanes(lanes);
      return table.Finish();
    }

    auto WritePlayer(
      Buffer& buffer,
      const Player& source
    )
    {
      const auto pingCause = source.here ? Cause::ThisComputer : Cause::ClientGivesNoPing;
      const auto linkCause = source.here ? Cause::ThisComputer : Cause::NoNativeLink;
      const auto lossCause = source.linked ? Cause::NoPacketCount : linkCause;
      const auto name = buffer.CreateString(source.name);
      wire::PlayerBuilder table(buffer);
      SCFA_RECORDING_PLAYER_FIELDS(STORE_METRIC)
      table.add_name(name);
      table.add_here(source.here);
      return table.Finish();
    }

    auto WriteScene(
      Buffer& buffer,
      const Scene& source
    )
    {
      const auto renderer = buffer.CreateString(source.renderer);
      const auto ticks =
        buffer.CreateVectorOfStructs<wire::Tick>(source.ticks.size(), [&](std::size_t index, auto* tick) {
        *tick = wire::Tick(source.ticks[index].age, source.ticks[index].ms);
      });
      const auto players = Vector(buffer, source.players, [&](const auto& value) {
        return WritePlayer(buffer, value);
      });
      const auto net = WriteNet(buffer, source.net);
      const auto kinds = Vector(buffer, source.kinds, [&](const auto& kind) {
        const auto name = buffer.CreateString(kind.name);
        const std::vector<std::uint64_t> indices(kind.members.begin(), kind.members.end());
        const auto members = buffer.CreateVector(indices);
        return wire::CreateProcessorKind(buffer, name, members);
      });
      const auto server = source.server ? WriteServer(buffer, *source.server) : flatbuffers::Offset<wire::ServerLink>{};
      wire::SceneBuilder table(buffer);
      SCFA_RECORDING_SCENE_FIELDS(STORE_METRIC)
      table.add_renderer(renderer);
      table.add_vsync(source.vsync);
      table.add_ticks(ticks);
      table.add_players(players);
      table.add_net(net);
      table.add_kinds(kinds);
      if (server.IsNull()) {
        table.add_server_cause(Cause::NoServerSession);
      } else {
        table.add_server(server);
      }
      return table.Finish();
    }

    auto WriteReading(
      Buffer& buffer,
      const Reading& source
    )
    {
      const bool measuredFrame = source.frameMs && std::isfinite(*source.frameMs);
      const bool measuredWaits = measuredFrame && source.waitsTold;
      const auto noWaits = measuredFrame ? Cause::RendererDoesNotTellWaits : Cause::NoFrameInLastSecond;
      const auto processors = Series(buffer, source.processors, Cause::NoTimePassed);
      const auto longest = Series(buffer, source.longest, Cause::NoValueInColumn);
      const auto longestWork = source.waitsTold ? Series(buffer, source.longestWork, Cause::NoValueInColumn)
                                                : flatbuffers::Offset<flatbuffers::Vector<const wire::SeriesValue*>>{};
      const auto speeds = Series(buffer, source.speeds, Cause::NoValueInColumn);
      const auto scene = WriteScene(buffer, source.scene);
      wire::ReadingBuilder table(buffer);
      SCFA_RECORDING_READING_FIELDS(STORE_METRIC)
      table.add_in_game(source.inGame);
      table.add_paused(source.paused);
      table.add_over(source.over);
      table.add_limit(WireLimit(source.limit));
      table.add_processors(processors);
      table.add_longest(longest);
      if (longestWork.IsNull()) {
        table.add_longest_work_cause(Cause::RendererDoesNotTellWaits);
      } else {
        table.add_longest_work(longestWork);
      }
      table.add_speeds(speeds);
      table.add_scene(scene);
      return table.Finish();
    }

#undef STORE_METRIC

    template <typename T>
    flatbuffers::Optional<T> Optional(
      const std::optional<T>& value
    )
    {
      return value ? flatbuffers::Optional<T>(*value) : flatbuffers::nullopt;
    }

    auto WritePosition(
      Buffer& buffer,
      const RecordingPosition& position
    )
    {
      flatbuffers::Offset<wire::ReplayReference> replay;
      if (position.replay) {
        const auto& reference = *position.replay;
        const auto kind = buffer.CreateString(reference.kind);
        const auto source = buffer.CreateString(reference.source);
        const auto onlineId = buffer.CreateString(reference.onlineId);
        const auto companionName = reference.companionName ? buffer.CreateString(*reference.companionName)
                                                           : flatbuffers::Offset<flatbuffers::String>{};
        replay = wire::CreateReplayReference(buffer, kind, source, onlineId, companionName);
      }
      return wire::CreatePosition(
        buffer,
        position.elapsedNs,
        Optional(Known(position.session, position.session != 0)),
        Optional(Known(position.replaySegment, position.replaySegment != 0)),
        Optional(position.gameTick),
        Optional(position.presentSerial),
        replay,
        Optional(Known(position.gameVersion, position.gameVersion > 0)),
        position.playingReplay,
        Optional(WireSelectedBy(position.selectedBy)),
        Optional(WireMountedOutcome(position.mountedOutcome)),
        Optional(Known(position.mountedValue, position.mountedValue > 0)),
        Optional(Known(position.mountedFallback, position.mountedFallback > 0))
      );
    }

    auto WriteHeader(
      Buffer& buffer,
      const RecordingBuild& build
    )
    {
      const auto commit = buffer.CreateString(build.engineCommit);
      const auto identity = buffer.CreateString(build.engineBuild);
      const auto facts = wire::CreateBuildFacts(buffer, commit, identity, build.engineDirty);
      flatbuffers::Offset<wire::GraphicsFacts> graphics;
      if (build.graphics) {
        const auto& device = *build.graphics;
        const auto api = buffer.CreateString(device.api);
        const auto adapter = buffer.CreateString(device.adapter);
        const auto driver = buffer.CreateString(device.driver);
        const auto featureLevel = buffer.CreateString(device.featureLevel);
        const auto swapChain = buffer.CreateString(device.swapChain);
        graphics = wire::CreateGraphicsFacts(
          buffer,
          api,
          adapter,
          driver,
          featureLevel,
          swapChain,
          Optional(Known(device.vendorId, device.vendorId != 0)),
          Optional(Known(device.deviceId, device.deviceId != 0)),
          Optional(Known(device.dedicatedBytes, device.dedicatedBytes != 0)),
          Optional(Known(device.sharedBytes, device.sharedBytes != 0)),
          device.softwareRenderer
        );
      }
      return wire::CreateHeader(
        buffer,
        facts,
        graphics,
        Optional(Known(build.logicalProcessors, build.logicalProcessors != 0)),
        Optional(Known(build.dataVersion, build.dataVersion > 0)),
        build.metricsSamplePercent,
        Optional(WireMountedOutcome(build.mountedOutcome)),
        Optional(Known(build.mountedValue, build.mountedValue > 0)),
        Optional(Known(build.mountedFallback, build.mountedFallback > 0))
      );
    }
  } // namespace

  PerformanceRecordingFile::PerformanceRecordingFile()
    : mBuilder(std::make_unique<Buffer>())
  {}
  PerformanceRecordingFile::PerformanceRecordingFile(PerformanceRecordingFile&&) noexcept = default;
  PerformanceRecordingFile::~PerformanceRecordingFile() = default;

  std::expected<PerformanceRecordingFile, RecordingFileError> PerformanceRecordingFile::Open(
    const std::filesystem::path& path,
    const RecordingBuild& build
  )
  {
    PerformanceRecordingFile writer;
    auto& buffer = *writer.mBuilder;
    const auto header = WriteHeader(buffer, build);
    wire::FinishSizePrefixedRecordBuffer(buffer, wire::CreateRecord(buffer, wire::RecordBody::Header, header.Union()));
    const std::span bytes(buffer.GetBufferPointer(), buffer.GetSize());
    if (!wire::FinishedHeaderFrameIsAdmissible(bytes)) {
      return std::unexpected(Failure(RecordingFileFailure::InvalidPayload));
    }

    errno = 0;
    writer.mFile.open(path, std::ios::binary | std::ios::out | std::ios::noreplace);
    if (!writer.mFile) {
      return std::unexpected(StreamFailure(RecordingFileFailure::Open, 0, errno));
    }
    if (const auto written = writer.WriteFrame(bytes, 0); !written) {
      return std::unexpected(written.error());
    }
    return writer;
  }

  std::expected<void, RecordingFileError> PerformanceRecordingFile::WriteFrame(
    std::span<const std::uint8_t> bytes,
    std::uint64_t sequence
  )
  {
    flatbuffers::Verifier verifier(bytes.data(), bytes.size());
    if (!wire::VerifySizePrefixedRecordBuffer(verifier)) {
      return std::unexpected(Failure(RecordingFileFailure::InvalidPayload, sequence));
    }
    const auto digest = wire::DigestOfFrameBytes(bytes);
    errno = 0;
    mFile.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    mFile.write(reinterpret_cast<const char*>(digest.data()), static_cast<std::streamsize>(digest.size()));
    mFile.flush();
    if (!mFile) {
      const auto error = errno;
      mFile.close();
      return std::unexpected(StreamFailure(RecordingFileFailure::Write, sequence, error));
    }
    return {};
  }

  std::expected<void, RecordingFileError> PerformanceRecordingFile::Append(
    std::uint64_t sequence,
    const Reading& reading,
    const RecordingPosition& position
  )
  {
    if (!mFile.is_open()) {
      return std::unexpected(Failure(RecordingFileFailure::Stopped, sequence));
    }
    if (sequence <= mLastSequence) {
      return std::unexpected(Failure(RecordingFileFailure::Sequence, sequence));
    }
    if (position.replay && position.replay->kind.empty()) {
      return std::unexpected(Failure(RecordingFileFailure::InvalidPayload, sequence));
    }
    auto& buffer = *mBuilder;
    buffer.Clear();
    const auto savedPosition = WritePosition(buffer, position);
    const auto metrics = WriteReading(buffer, AnonymizePerformanceReading(reading));
    const auto sample = wire::CreateSample(buffer, sequence, savedPosition, metrics);
    wire::FinishSizePrefixedRecordBuffer(buffer, wire::CreateRecord(buffer, wire::RecordBody::Sample, sample.Union()));
    auto result = WriteFrame({buffer.GetBufferPointer(), buffer.GetSize()}, sequence);
    if (result) {
      mLastSequence = sequence;
    }
    return result;
  }

  std::expected<void, RecordingFileError> PerformanceRecordingFile::Finish(
    std::uint64_t finalSequence,
    bool clean
  )
  {
    if (!mFile.is_open()) {
      return std::unexpected(Failure(RecordingFileFailure::Stopped, finalSequence));
    }
    if (finalSequence < mLastSequence) {
      return std::unexpected(Failure(RecordingFileFailure::Sequence, finalSequence));
    }
    auto& buffer = *mBuilder;
    buffer.Clear();
    const auto end = wire::CreateEnd(buffer, finalSequence, clean);
    wire::FinishSizePrefixedRecordBuffer(buffer, wire::CreateRecord(buffer, wire::RecordBody::End, end.Union()));
    auto result = WriteFrame({buffer.GetBufferPointer(), buffer.GetSize()}, finalSequence);
    if (result) {
      errno = 0;
      mFile.close();
      if (!mFile) {
        return std::unexpected(StreamFailure(RecordingFileFailure::Close, finalSequence, errno));
      }
    }
    return result;
  }
} // namespace moho::perfpanel
