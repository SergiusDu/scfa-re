// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "adapters/file/TypedRecording.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <concepts>
#include <limits>
#include <stdexcept>
#include <utility>

#include "PerformanceRecording_generated.h"
#include "adapters/file/TypedFrameInput.h"
#include "moho/telemetry/format/layout/PerformanceRecordingFrameExtentAndDigest.h"
#include "moho/telemetry/format/layout/PerformanceRecordingMetricFields.h"
#include "moho/telemetry/format/layout/PerformanceRecordingValueCauseAdmission.h"

namespace scfa::performance
{
  namespace
  {
    namespace wire = moho::perfpanel::recording;
    using wire::Cause;
    using online::JsonArray;
    using online::JsonBool;
    using online::JsonDigits;
    using online::JsonNumber;
    using online::JsonObject;
    using online::JsonString;

    JsonNode String(
      const flatbuffers::String* value
    )
    {
      return value ? JsonString(value->str()) : JsonNode{};
    }

    JsonNode NonEmpty(
      const flatbuffers::String* value
    )
    {
      return value && value->size() ? String(value) : JsonNode{};
    }

    JsonNode Scalar(
      bool value
    )
    {
      return JsonBool(value);
    }

    template <std::integral T>
    JsonNode Scalar(
      T value
    )
    {
      const auto digits = std::to_string(value);
      if constexpr (std::unsigned_integral<T>) {
        if (value > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
          return JsonString(digits);
        }
      }
      return JsonDigits(digits);
    }

    template <std::floating_point T>
    JsonNode Scalar(
      T value
    )
    {
      if (!std::isfinite(value)) {
        throw std::runtime_error("non-finite recorded metric");
      }
      return JsonNumber(value);
    }

    template <typename T>
    JsonNode Scalar(
      const flatbuffers::Optional<T>& value
    )
    {
      return value ? Scalar(*value) : JsonNode{};
    }

    // Known values stay words; a value appended by a newer writer stays the number it was written as, as Reason
    // does for Cause, so the two never read alike and the rest of the frame still decodes.
    template <typename Enum, std::size_t Count>
    JsonNode Word(
      Enum value,
      const std::array<const char*, Count>& names
    )
    {
      const auto raw = static_cast<std::int64_t>(value);
      if (raw < 0 || static_cast<std::uint64_t>(raw) >= names.size()) {
        return Scalar(raw);
      }
      return JsonString(names[static_cast<std::size_t>(raw)]);
    }

    JsonNode Reason(
      Cause cause
    )
    {
      if (cause > Cause::MAX) {
        return Scalar(static_cast<std::uint16_t>(cause));
      }
      return JsonString(wire::EnumNameCause(cause));
    }

    auto ValueAdmission(
      bool present,
      const flatbuffers::Optional<Cause>& cause
    )
    {
      return wire::AdmissionOfValueCause(
        present, cause ? std::optional{static_cast<std::uint16_t>(*cause)} : std::nullopt
      );
    }

    struct MetricObject
    {
      void Field(
        const char* name,
        JsonNode value
      )
      {
        values.emplace_back(name, std::move(value));
      }

      template <typename T>
      void Optional(
        const char* name,
        const flatbuffers::Optional<T>& value,
        const flatbuffers::Optional<Cause>& cause
      )
      {
        const auto admission = ValueAdmission(static_cast<bool>(value), cause);
        if (admission == wire::ValueCauseAdmission::Contradictory) {
          throw std::runtime_error(std::string(name) + " has both a value and an unavailable reason");
        }
        Field(name, Scalar(value));
        if (admission == wire::ValueCauseAdmission::AbsentWithCause) {
          unavailable.emplace_back(name, Reason(*cause));
        } else if (admission == wire::ValueCauseAdmission::AbsentWithoutCause) {
          unavailable.emplace_back(name, JsonString("NotRecorded"));
        }
      }

      void Child(
        const char* name,
        MetricObject child
      )
      {
        Field(name, JsonObject(std::move(child.values)));
        if (!child.unavailable.empty()) {
          unavailable.emplace_back(name, JsonObject(std::move(child.unavailable)));
        }
      }

      template <typename Vector, typename Convert>
      void List(
        const char* name,
        const Vector& input,
        Convert convert
      )
      {
        std::vector<JsonNode> entries;
        std::vector<JsonNode> reasons;
        entries.reserve(input.size());
        for (const auto& value : input) {
          auto entry = convert(value);
          if (!entry.unavailable.empty()) {
            reasons.push_back(
              JsonObject({{"index", Scalar(entries.size())}, {"fields", JsonObject(std::move(entry.unavailable))}})
            );
          }
          entries.push_back(JsonObject(std::move(entry.values)));
        }
        Field(name, JsonArray(std::move(entries)));
        if (!reasons.empty()) {
          unavailable.emplace_back(name, JsonArray(std::move(reasons)));
        }
      }

      void Series(
        const char* name,
        const flatbuffers::Vector<const wire::SeriesValue*>& input
      )
      {
        std::vector<JsonNode> entries;
        std::vector<JsonNode> reasons;
        entries.reserve(input.size());
        for (const auto* value : input) {
          if (value->cause() == Cause::Unset) {
            entries.push_back(Scalar(value->value()));
          } else {
            reasons.push_back(JsonObject({{"index", Scalar(entries.size())}, {"cause", Reason(value->cause())}}));
            entries.emplace_back();
          }
        }
        Field(name, JsonArray(std::move(entries)));
        if (!reasons.empty()) {
          unavailable.emplace_back(name, JsonArray(std::move(reasons)));
        }
      }

      std::vector<std::pair<std::string, JsonNode>> values;
      std::vector<std::pair<std::string, JsonNode>> unavailable;
    };

#define READ_METRIC(field, key, native, fallback) result.Optional(key, source.field(), source.field##_cause());

    MetricObject ReadColumn(
      const wire::NetColumn& source
    )
    {
      MetricObject result;
      SCFA_RECORDING_NET_COLUMNS_FIELDS(READ_METRIC)
      result.Field("waited", Scalar(source.waited()));
      return result;
    }

    MetricObject ReadNetSample(
      const wire::NetSample& source
    )
    {
      MetricObject result;
      SCFA_RECORDING_NET_SAMPLE_FIELDS(READ_METRIC)
      result.Field("paused", Scalar(source.paused()));
      result.Field("wait", Word(source.wait(), std::array{"nothing", "readiness", "data", "answer"}));
      result.Field("waitsFor", String(source.waits_for()));
      result.Field("server", Scalar(source.server()));
      return result;
    }

    MetricObject ReadNet(
      const wire::NetReading& source
    )
    {
      MetricObject result;
      SCFA_RECORDING_NET_FIELDS(READ_METRIC)
      result.List("columns", *source.columns(), [](const auto* column) {
        return ReadColumn(*column);
      });
      result.Field("waitsFor", String(source.waits_for()));
      result.Child("last", ReadNetSample(*source.last()));
      return result;
    }

    MetricObject ReadLane(
      const wire::Lane& source
    )
    {
      MetricObject result;
      SCFA_RECORDING_LANE_FIELDS(READ_METRIC)
      result.Field("name", String(source.name()));
      return result;
    }

    MetricObject ReadServer(
      const wire::ServerLink& source
    )
    {
      MetricObject result;
      SCFA_RECORDING_SERVER_FIELDS(READ_METRIC)
      result.Field("lateViews", Scalar(source.late_views()));
      result.Field("madeUp", Scalar(source.made_up()));
      result.Field("missing", Scalar(source.missing()));
      result.Field("catchUps", Scalar(source.catch_ups()));
      result.Field("predicts", Scalar(source.predicts()));
      result.Field("corrections", Scalar(source.corrections()));
      result.List("lanes", *source.lanes(), [](const auto* lane) {
        return ReadLane(*lane);
      });
      return result;
    }

    MetricObject ReadPlayer(
      const wire::Player& source
    )
    {
      MetricObject result;
      SCFA_RECORDING_PLAYER_FIELDS(READ_METRIC)
      result.Field("name", String(source.name()));
      result.Field("here", Scalar(source.here()));
      return result;
    }

    MetricObject ReadScene(
      const wire::Scene& source
    )
    {
      MetricObject result;
      SCFA_RECORDING_SCENE_FIELDS(READ_METRIC)
      result.Field("renderer", String(source.renderer()));
      result.Field("vsync", Scalar(source.vsync()));
      result.List("ticks", *source.ticks(), [](const wire::Tick* tick) {
        MetricObject entry;
        entry.Field("ageSeconds", Scalar(tick->age()));
        entry.Field("tickMs", Scalar(tick->ms()));
        return entry;
      });
      result.List("players", *source.players(), [](const auto* player) {
        return ReadPlayer(*player);
      });
      result.Child("net", ReadNet(*source.net()));
      result.List("kinds", *source.kinds(), [](const wire::ProcessorKind* kind) {
        MetricObject entry;
        entry.Field("name", String(kind->name()));
        std::vector<JsonNode> members;
        members.reserve(kind->members()->size());
        for (const auto member : *kind->members()) {
          members.push_back(Scalar(member));
        }
        entry.Field("members", JsonArray(std::move(members)));
        return entry;
      });
      const auto serverAdmission = ValueAdmission(source.server() != nullptr, source.server_cause());
      if (serverAdmission == wire::ValueCauseAdmission::Contradictory) {
        throw std::runtime_error("server needs either a link or an unavailable reason");
      }
      if (source.server()) {
        result.Child("server", ReadServer(*source.server()));
      } else {
        result.Field("server", {});
        result.unavailable.emplace_back(
          "server",
          serverAdmission == wire::ValueCauseAdmission::AbsentWithCause ? Reason(*source.server_cause())
                                                                        : JsonString("NotRecorded")
        );
      }
      return result;
    }

    MetricObject ReadMetrics(
      const wire::Reading& source
    )
    {
      MetricObject result;
      SCFA_RECORDING_READING_FIELDS(READ_METRIC)
      result.Field("inGame", Scalar(source.in_game()));
      result.Field("paused", Scalar(source.paused()));
      result.Field("over", Scalar(source.over()));
      result.Field("limit", Word(source.limit(), std::array{"unknown", "frameLimit", "display", "gpu", "cpu"}));
      result.Series("processorShares", *source.processors());
      result.Series("longestMsByColumn", *source.longest());
      const auto workAdmission = ValueAdmission(source.longest_work() != nullptr, source.longest_work_cause());
      if (workAdmission == wire::ValueCauseAdmission::Contradictory) {
        throw std::runtime_error("work history needs either values or an unavailable reason");
      }
      if (source.longest_work()) {
        result.Series("longestWorkMsByColumn", *source.longest_work());
      } else {
        result.Field("longestWorkMsByColumn", {});
        result.unavailable.emplace_back(
          "longestWorkMsByColumn",
          workAdmission == wire::ValueCauseAdmission::AbsentWithCause ? Reason(*source.longest_work_cause())
                                                                      : JsonString("NotRecorded")
        );
      }
      result.Series("speedSharesByBeat", *source.speeds());
      result.Child("scene", ReadScene(*source.scene()));
      return result;
    }

#undef READ_METRIC

    JsonNode ReadPosition(
      const wire::Position& source
    )
    {
      const auto* replay = source.replay();
      return JsonObject(
        {{"elapsedNs", Scalar(source.elapsed_ns())},
         {"session", Scalar(source.session())},
         {"replaySegment", Scalar(source.replay_segment())},
         {"gameTick", Scalar(source.game_tick())},
         {"presentSerial", Scalar(source.present_serial())},
         {"replay",
          replay ? JsonObject(
                     {{"kind", String(replay->kind())},
                      {"source", NonEmpty(replay->source())},
                      {"onlineId", NonEmpty(replay->online_id())},
                      {"companionName", String(replay->companion_name())}}
                   )
                 : JsonNode{}},
         {"gameVersion", Scalar(source.game_version())},
         {"playingReplay", Scalar(source.playing_replay())},
         {"selectedBy",
          source.selected_by() ? Word(*source.selected_by(),
                                     std::array{"unset", "ConsoleOverride", "Replay", "GameData",
                                                "GameDataFallback", "NotSelectedHere"})
                               : JsonNode{}},
         {"mountedOutcome",
          source.mounted_outcome() ? Word(
                                       *source.mounted_outcome(),
                                       std::array{"unset", "Value", "NoFileSystem", "FileNotFound",
                                                  "FileNotReadable", "NotParseable", "NotReadConsoleChose",
                                                  "NotReadForThisMatch", "NotReadYet"})
                                   : JsonNode{}},
         {"mountedValue", Scalar(source.mounted_value())},
         {"mountedFallback", Scalar(source.mounted_fallback())}}
      );
    }

    JsonNode ReadHeader(
      const wire::Header& source
    )
    {
      const auto& build = *source.build();
      const auto* device = source.graphics();
      return JsonObject(
        {{"type", JsonString("session")},
         {"format", Scalar(1)},
         {"metadata",
          JsonObject(
            {{"engineCommit", String(build.commit())},
             {"engineBuild", String(build.identity())},
             {"engineDirty", Scalar(build.dirty())},
             {"dataVersion", Scalar(source.data_version())},
             {"mountedOutcome",
              source.mounted_outcome() ? Word(
                                           *source.mounted_outcome(),
                                           std::array{"unset", "Value", "NoFileSystem", "FileNotFound",
                                                      "FileNotReadable", "NotParseable", "NotReadConsoleChose",
                                                      "NotReadForThisMatch", "NotReadYet"})
                                       : JsonNode{}},
             {"mountedValue", Scalar(source.mounted_value())},
             {"mountedFallback", Scalar(source.mounted_fallback())},
             {"logicalProcessors", Scalar(source.logical_processors())},
             {"metricsSamplePercent", Scalar(source.sample_rate())},
             {"graphics",
              device ? JsonObject(
                         {{"api", NonEmpty(device->api())},
                          {"adapter", NonEmpty(device->adapter())},
                          {"driver", NonEmpty(device->driver())},
                          {"featureLevel", NonEmpty(device->feature_level())},
                          {"swapChain", NonEmpty(device->swap_chain())},
                          {"vendorId", Scalar(device->vendor_id())},
                          {"deviceId", Scalar(device->device_id())},
                          {"dedicatedBytes", Scalar(device->dedicated_bytes())},
                          {"sharedBytes", Scalar(device->shared_bytes())},
                          {"softwareRenderer", Scalar(device->software_renderer())}}
                       )
                     : JsonNode{}}}
          )}}
      );
    }

    JsonNode Decode(
      const wire::Record& record
    )
    {
      switch (record.body_type()) {
      case wire::RecordBody::Header:
        return ReadHeader(*record.body_as_Header());
      case wire::RecordBody::Sample: {
        const auto& sample = *record.body_as_Sample();
        auto metrics = ReadMetrics(*sample.metrics());
        return JsonObject(
          {{"type", JsonString("sample")},
           {"sequence", JsonString(std::to_string(sample.sequence()))},
           {"raw",
            JsonObject(
              {{"position", ReadPosition(*sample.position())},
               {"metrics", JsonObject(std::move(metrics.values))},
               {"unavailable", JsonObject(std::move(metrics.unavailable))}}
            )}}
        );
      }
      case wire::RecordBody::End: {
        const auto& end = *record.body_as_End();
        return JsonObject(
          {{"type", JsonString("end")},
           {"sequence", JsonString(std::to_string(end.sequence()))},
           {"clean", Scalar(end.clean())}}
        );
      }
      default:
        throw std::runtime_error("unknown typed recording body");
      }
    }
  } // namespace

  TypedRecording::TypedRecording(
    std::FILE* const input,
    std::span<const std::uint8_t> prefix
  )
    : mInput(input)
    , mPrefix(prefix)
  {}

  JsonNode TypedRecording::Read(
    bool& partialTail,
    TypedRefusal& refusal
  )
  {
    const auto offset = mOffset;
    auto read = ReadTypedFrame(mInput, std::exchange(mPrefix, {}), offset);
    mOffset = read.nextOffset;
    switch (read.outcome) {
    case TypedFrameOutcome::NoFrame:
      return {};
    case TypedFrameOutcome::CutFrame:
      partialTail = true;
      return {};
    case TypedFrameOutcome::ReaderFailed:
      refusal = TypedRefusal::ReaderFailed;
      throw std::runtime_error(
        read.allocationFailed ? "cannot store typed recording frame" : "cannot read typed recording frame"
      );
    case TypedFrameOutcome::InvalidSize:
      refusal = TypedRefusal::Damaged;
      throw std::runtime_error("invalid typed recording frame size");
    case TypedFrameOutcome::Complete:
      break;
    }

    const std::span bytes(read.frame.data(), read.frame.size());
    const auto record = bytes.first(bytes.size() - wire::kDigestBytes);
    if (!std::ranges::equal(wire::DigestOfFrameBytes(record), bytes.last(wire::kDigestBytes))) {
      refusal = TypedRefusal::Damaged;
      throw std::runtime_error("typed recording frame digest does not match at byte " + std::to_string(offset));
    }
    // The identifier is believed only behind a right digest (contract section 8.3
    // row 11): behind the size prefix and the root offset, the schema's
    // `file_identifier "PR01"` (PerformanceRecording.fbs). A whole frame whose
    // claim was digested rightly under another identifier is another schema,
    // not damage to this one; the verifier below would refuse both alike.
    const auto identifierAt = wire::kSizePrefixBytes + sizeof(flatbuffers::uoffset_t);
    const auto actualIdentifier = record.subspan(identifierAt, flatbuffers::kFileIdentifierLength);
    if (!std::equal(actualIdentifier.begin(), actualIdentifier.end(), wire::RecordIdentifier())) {
      refusal = TypedRefusal::NotSupported;
      throw std::runtime_error("typed recording frame identifier is not PR01 at byte " + std::to_string(offset));
    }
    flatbuffers::Verifier verifier(record.data(), record.size());
    if (!wire::VerifySizePrefixedRecordBuffer(verifier)) {
      refusal = TypedRefusal::Damaged;
      throw std::runtime_error("invalid PR01 typed recording frame at byte " + std::to_string(offset));
    }
    const auto& decoded = *wire::GetSizePrefixedRecord(record.data());
    switch (decoded.body_type()) {
    case wire::RecordBody::Header:
    case wire::RecordBody::Sample:
    case wire::RecordBody::End:
      break;
    case wire::RecordBody::NONE:
      refusal = TypedRefusal::Contradictory;
      throw std::runtime_error("typed recording frame has no body at byte " + std::to_string(offset));
    default:
      refusal = TypedRefusal::NotSupported;
      throw std::runtime_error("typed recording frame body is not supported at byte " + std::to_string(offset));
    }
    try {
      return Decode(decoded);
    } catch (const std::runtime_error&) {
      // The structure passed; what it means was refused (contract section 8.3 row 13).
      refusal = TypedRefusal::Contradictory;
      throw;
    }
  }
} // namespace scfa::performance
