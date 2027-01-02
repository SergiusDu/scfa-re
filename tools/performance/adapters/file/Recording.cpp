// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "adapters/file/Recording.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <new>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_set>
#include <utility>

#include "adapters/file/TypedFileRead.h"
#include "adapters/file/TypedRecording.h"
#include "core/CameraTimeline.h"
#include "core/FrameStages.h"
#include "core/JsonFields.h"
#include "core/Peaks.h"
#include "moho/telemetry/format/layout/PerformanceRecordingFamily.h"
#include "online/Json.h"

namespace scfa::performance
{
  namespace
  {
    constexpr std::size_t kMaxDetails = 32;
    constexpr std::size_t kMaxRecordBytes = 16U * 1024U * 1024U;
    constexpr std::size_t kMaxSessionContextBytes = 64U * 1024U;

    enum class LineKind
    {
      Complete,
      End,
      PartialTail,
      Oversized
    };

    class RecordingLines
    {
    public:
      RecordingLines(
        std::FILE* const input,
        std::string_view prefix
      )
        : mInput(input)
        , mRemaining(prefix)
      {}

      [[nodiscard]] LineKind Read(
        std::string& line
      )
      {
        line.clear();
        bool oversized = false;
        for (;;) {
          if (mRemaining.empty()) {
            const auto read = ReadTypedFile(mInput, mBlock);
            // Bytes a failed reading delivered stand first: a complete line among them is a
            // verified record and is returned; the failure itself is answered by the next
            // read, which finds the error indicator already standing and delivers nothing.
            mRemaining = {reinterpret_cast<const char*>(mBlock.data()), read.bytesDelivered};
            if (mRemaining.empty()) {
              if (read.outcome == TypedFileReadOutcome::ReadFailed) {
                throw std::runtime_error("cannot read recording");
              }
              return line.empty() && !oversized ? LineKind::End : LineKind::PartialTail;
            }
          }
          const auto end = mRemaining.find('\n');
          const auto piece = mRemaining.substr(0, end);
          if (!oversized && piece.size() <= kMaxRecordBytes - line.size()) {
            line.append(piece);
          } else {
            oversized = true;
          }
          if (end != std::string_view::npos) {
            mRemaining.remove_prefix(end + 1);
            return oversized ? LineKind::Oversized : LineKind::Complete;
          }
          mRemaining = {};
        }
      }

    private:
      std::FILE* mInput;
      std::array<std::uint8_t, 64U * 1024U> mBlock;
      std::string_view mRemaining;
    };

    void RequireUtf8(
      const std::string_view text
    )
    {
      std::string_view::size_type at = 0;
      while (at < text.size()) {
        const auto lead = static_cast<unsigned char>(text[at++]);
        if (lead < 0x80) {
          continue;
        }
        if (lead < 0xC2 || lead > 0xF4) {
          throw std::runtime_error("invalid UTF-8");
        }
        const auto tails = lead < 0xE0 ? 1U : lead < 0xF0 ? 2U : 3U;
        if (text.size() - at < tails) {
          throw std::runtime_error("incomplete UTF-8");
        }
        const auto firstTail = static_cast<unsigned char>(text[at]);
        if (
          (lead == 0xE0 && firstTail < 0xA0) || (lead == 0xED && firstTail >= 0xA0) ||
          (lead == 0xF0 && firstTail < 0x90) || (lead == 0xF4 && firstTail >= 0x90)
        ) {
          throw std::runtime_error("invalid UTF-8");
        }
        for (unsigned i = 0; i < tails; ++i) {
          if ((static_cast<unsigned char>(text[at++]) & 0xC0) != 0x80) {
            throw std::runtime_error("invalid UTF-8 continuation");
          }
        }
      }
    }

    void RequireJsonStrings(
      const std::string_view text
    )
    {
      bool inside = false;
      for (std::size_t at = 0; at < text.size(); ++at) {
        const char c = text[at];
        if (c == '"') {
          inside = !inside;
        } else if (inside && c == '\\') {
          ++at;
          if (at == text.size() || std::string_view(R"("\/bfnrtu)").find(text[at]) == std::string_view::npos) {
            throw std::runtime_error("invalid JSON string escape");
          }
        } else if (inside && static_cast<unsigned char>(c) < 0x20) {
          throw std::runtime_error("unescaped control character in JSON string");
        }
      }
    }

    void ValidateValues(
      const JsonNode& value
    )
    {
      if (
        value.kind == Kind::Number && !std::isfinite(value.number) &&
        value.text.find_first_of(".eE") != std::string::npos
      ) {
        throw std::runtime_error("JSON number is outside the recording codec's finite range");
      }
      if (value.kind == Kind::Object) {
        std::unordered_set<std::string_view> names;
        names.reserve(value.members.size());
        for (const auto& [key, child] : value.members) {
          if (!names.insert(key).second) {
            throw std::runtime_error("duplicate JSON field " + key);
          }
          ValidateValues(child);
        }
      }
      if (value.kind == Kind::Array) {
        for (const auto& child : value.items) {
          ValidateValues(child);
        }
      }
    }

    JsonNode ReadRecord(
      const std::string& line
    )
    {
      RequireUtf8(line);
      RequireJsonStrings(line);
      auto record = online::ParseJson(line);
      if (!record) {
        throw std::runtime_error(record.error());
      }
      static_cast<void>(Require(&*record, Kind::Object, "record must be a JSON object"));
      ValidateValues(*record);
      return std::move(*record);
    }

    struct Position
    {
      const JsonNode& raw;
      const JsonNode& value;
      const JsonNode* metrics;
      std::optional<std::int64_t> tick;
      std::optional<std::uint64_t> session;
      std::optional<std::uint64_t> segment;
      const JsonNode* replay;
    };

    [[nodiscard]] Position PositionOf(
      const JsonNode& record
    )
    {
      constexpr std::string_view required = "sample needs raw.position and raw.metrics objects";
      const auto& raw = Require(record.Get("raw"), Kind::Object, required);
      const auto& value = Require(raw.Get("position"), Kind::Object, required);
      const JsonNode* metrics = &Require(raw.Get("metrics"), Kind::Object, required);
      if (
        const auto* collected = raw.Get("metricsCollected");
        collected != nullptr && !Require(collected, Kind::Bool, "metricsCollected must be a boolean").boolean
      ) {
        if (!metrics->members.empty()) {
          throw std::runtime_error("a trace-only record must have empty metrics");
        }
        metrics = nullptr;
      }
      const auto* tick = value.Get("gameTick");
      if (tick == nullptr) {
        throw std::runtime_error("sample gameTick must be an integer or null");
      }
      auto* replay = value.Get("replay");
      if (replay != nullptr && replay->kind == Kind::Null) {
        replay = nullptr;
      }
      if (replay != nullptr && replay->kind != Kind::Object) {
        throw std::runtime_error("replay must be an object or null");
      }
      return {
        raw,
        value,
        metrics,
        Tick(tick, "sample gameTick"),
        OptionalUnsigned(value.Get("session"), "session"),
        OptionalUnsigned(value.Get("replaySegment"), "replaySegment"),
        replay
      };
    }

    [[nodiscard]] bool ContainsInput(
      const JsonNode& raw,
      const std::uint64_t event
    )
    {
      const auto hasReceipt = [event](const JsonNode& receipt) {
        return EventId(receipt) == event;
      };
      if (const auto* window = raw.Get("inputWindowTrace"); window != nullptr && window->kind != Kind::Null) {
        const auto& receipts = Require(
          window->kind == Kind::Object ? window->Get("receipts") : nullptr,
          Kind::Array,
          "input window trace needs a receipts array"
        );
        if (std::ranges::any_of(receipts.items, hasReceipt)) {
          return true;
        }
      }
      const auto* trace = raw.Get("inputFrameTrace");
      if (trace == nullptr || trace->kind == Kind::Null) {
        return false;
      }
      const auto& frames = Require(
        trace->kind == Kind::Object ? trace->Get("frames") : nullptr,
        Kind::Array,
        "input frame trace needs a frames array"
      );
      return std::ranges::any_of(frames.items, [&](const JsonNode& frame) {
        const auto& effects = Require(
          frame.kind == Kind::Object ? frame.Get("effects") : nullptr, Kind::Array, "input frame needs an effects array"
        );
        return std::ranges::any_of(effects.items, hasReceipt);
      });
    }

    struct ReplayReference
    {
      std::optional<std::uint64_t> session;
      std::optional<std::uint64_t> segment;
      JsonNode replay;
      JsonNode companion;
    };

    // A stored companion name is a plan made at bind, not a claim about a file. Observe the sibling itself,
    // without reading it: regular is `found` (content unverified), anything else has a name of its own.
    // An invalid name is refused before any joined lookup, because recordings come from strangers.
    // Without a folder the caller gave no recording location, so nothing is observed: the companion stays
    // null and the working directory is not searched by accident; "." is the caller's explicit choice.
    [[nodiscard]] JsonNode CompanionOf(
      const JsonNode& replay,
      const std::filesystem::path& folder
    )
    {
      const JsonNode* stored = replay.Get("companionName");
      if (stored == nullptr) {
        stored = replay.Get("companion_name");
      }
      if (stored == nullptr || stored->kind == Kind::Null) {
        return {};
      }
      const auto invalid = [] {
        return online::JsonObject({{"file", online::JsonString("invalidName")}});
      };
      if (stored->kind != Kind::String) {
        return invalid();
      }
      const std::string& name = stored->text;
      if (
        name.empty() || name == "." || name == ".." || name.find('/') != std::string::npos ||
        name.find('\\') != std::string::npos || name.find(':') != std::string::npos ||
        name.find('\0') != std::string::npos
      ) {
        return invalid();
      }
      if (folder.empty()) {
        return {};
      }
      std::filesystem::path siblingPath;
      try {
        siblingPath = folder / std::filesystem::path(std::u8string(name.begin(), name.end()));
      } catch (const std::exception& error) {
        return online::JsonObject(
          {{"file", online::JsonString("cannotCheck")}, {"error", online::JsonString(error.what())}}
        );
      }
      std::error_code error;
      const auto sibling = std::filesystem::symlink_status(siblingPath, error);
      if (error) {
        if (error == std::errc::no_such_file_or_directory) {
          return online::JsonObject({{"file", online::JsonString("notFound")}});
        }
        return online::JsonObject(
          {{"file", online::JsonString("cannotCheck")}, {"error", online::JsonString(error.message())}}
        );
      }
      if (sibling.type() == std::filesystem::file_type::not_found) {
        return online::JsonObject({{"file", online::JsonString("notFound")}});
      }
      return online::JsonObject(
        {{"file", online::JsonString(sibling.type() == std::filesystem::file_type::regular ? "found" : "notAFile")}}
      );
    }

    [[nodiscard]] bool SameJson(
      const JsonNode& first,
      const JsonNode& second
    )
    {
      if (
        first.kind != second.kind || first.boolean != second.boolean || first.text != second.text ||
        first.items.size() != second.items.size() || first.members.size() != second.members.size()
      ) {
        return false;
      }
      for (const auto& [key, value] : first.members) {
        const auto* other = second.Get(key);
        if (other == nullptr || !SameJson(value, *other)) {
          return false;
        }
      }
      return std::ranges::equal(first.items, second.items, SameJson);
    }

    struct Summary
    {
      std::uint64_t lastSequence = 0;
      std::uint64_t samples = 0;
      std::uint64_t metricSamples = 0;
      std::uint64_t missing = 0;
      std::uint64_t gapCount = 0;
      std::uint64_t menu = 0;
      std::uint64_t replay = 0;
      std::uint64_t matched = 0;
      std::uint64_t emitted = 0;
      bool complete = false;
      bool partialTail = false;
      std::optional<std::uint64_t> damagedLine;
      std::string damage;
      std::string refusalStatus;
      bool replayContextTruncated = false;
      JsonNode firstMatched;
      JsonNode lastMatched;
      JsonNode firstReplay;
      JsonNode lastReplay;
      JsonNode sessionContext;
      bool sessionContextTooLarge = false;
      std::vector<JsonNode> gaps;
      std::vector<std::uint64_t> segments;
      std::vector<ReplayReference> references;
      std::filesystem::path folder;

      void RecordGap(
        const std::uint64_t sequence,
        const bool sample
      )
      {
        const auto missingHere = sequence - lastSequence - static_cast<std::uint64_t>(sample);
        if (missingHere != 0) {
          missing += missingHere;
          ++gapCount;
          if (gaps.size() < kMaxDetails) {
            gaps.push_back(
              online::JsonObject({{"from", Integer(lastSequence + 1)}, {"to", Integer(lastSequence + missingHere)}})
            );
          }
        }
        lastSequence = sequence;
      }

      void RecordReplay(
        const Position& position
      )
      {
        if (position.segment && !std::ranges::contains(segments, *position.segment)) {
          if (segments.size() < kMaxDetails) {
            segments.push_back(*position.segment);
          } else {
            replayContextTruncated = true;
          }
        }
        if (position.replay != nullptr && std::ranges::none_of(references, [&](const ReplayReference& reference) {
          return position.session == reference.session && position.segment == reference.segment &&
            SameJson(*position.replay, reference.replay);
        })) {
          if (references.size() < kMaxDetails) {
            references.push_back(
              {position.session, position.segment, *position.replay, CompanionOf(*position.replay, folder)}
            );
          } else {
            replayContextTruncated = true;
          }
        }
        if (position.value.Bool("playingReplay")) {
          if (replay++ == 0) {
            firstReplay = position.value;
          }
          lastReplay = position.value;
        }
      }

      [[nodiscard]] JsonNode ToJson(
        FrameStages* const frameStages
      )
      {
        std::ranges::sort(segments);
        std::vector<JsonNode> replaySegments;
        replaySegments.reserve(segments.size());
        for (const auto segment : segments) {
          replaySegments.push_back(Integer(segment));
        }
        std::vector<JsonNode> replayReferences;
        replayReferences.reserve(references.size());
        for (auto& reference : references) {
          replayReferences.push_back(
            online::JsonObject(
              {{"session", reference.session ? Integer(*reference.session) : JsonNode{}},
               {"replaySegment", reference.segment ? Integer(*reference.segment) : JsonNode{}},
               {"replay", std::move(reference.replay)},
               {"companion", std::move(reference.companion)}}
            )
          );
        }
        const auto omitted = gapCount - gaps.size();
        auto summary = online::JsonObject(
          {{"type", online::JsonString("summary")},
           {"status",
            online::JsonString(
              !refusalStatus.empty() ? refusalStatus
                : partialTail        ? "partial-tail"
                : complete           ? "complete"
                                     : "interrupted"
            )},
           {"damagedLine", damagedLine ? Integer(*damagedLine) : JsonNode{}},
           {"damage", damagedLine ? online::JsonString(damage) : JsonNode{}},
           {"samples", Integer(samples)},
           {"metricSamples", Integer(metricSamples)},
           {"lastSequence", Integer(lastSequence)},
           {"missingSamples", Integer(missing)},
           {"gapCount", Integer(gapCount)},
           {"gaps", online::JsonArray(std::move(gaps))},
           {"omittedGaps", Integer(omitted)},
           {"menuSamples", Integer(menu)},
           {"replaySamples", Integer(replay)},
           {"replaySegments", online::JsonArray(std::move(replaySegments))},
           {"replayReferences", online::JsonArray(std::move(replayReferences))},
           {"replayContextTruncated", online::JsonBool(replayContextTruncated)},
           {"sessionContext", std::move(sessionContext)},
           {"sessionContextTooLarge", online::JsonBool(sessionContextTooLarge)},
           {"matched", Integer(matched)},
           {"emitted", Integer(emitted)},
           {"firstMatchedPosition", std::move(firstMatched)},
           {"lastMatchedPosition", std::move(lastMatched)},
           {"firstReplayPosition", std::move(firstReplay)},
           {"lastReplayPosition", std::move(lastReplay)}}
        );
        if (frameStages) {
          summary.members.emplace_back("inputFrameStages", frameStages->Summary());
        }
        return summary;
      }
    };
  } // namespace

  void Inspect(
    std::FILE* const input,
    std::ostream& output,
    const Selection& selection,
    const std::filesystem::path& folder
  )
  {
    namespace wire = moho::perfpanel::recording;
    std::array<std::uint8_t, wire::kFamilyPrefixBytes> prefix{};
    // The delivered bytes decide the family even when the reading failed: a typed
    // prefix delivered before the failure keeps its classification and is refused by
    // the typed reader as a failed reading, while an old-family prefix reaches the
    // old line reader, whose first failed read is the old line 1 error with no summary.
    const auto prefixRead = ReadTypedFile(input, prefix);
    const std::span initial(prefix.data(), prefixRead.bytesDelivered);
    const bool typed = wire::FamilyOf(initial) == wire::Family::Typed;
    RecordingLines lines(input, {reinterpret_cast<const char*>(initial.data()), initial.size()});
    TypedRecording frames(input, initial);
    Summary summary;
    summary.folder = folder;
    std::optional<FrameStages> frameStages;
    std::optional<Peaks> peaks;
    CameraTimeline cameraTimeline;
    if (selection.peakCount != 0) {
      peaks.emplace(selection.peakCount, selection.cameraBinUnits);
    }
    if (selection.frameStages || peaks) {
      frameStages.emplace();
    }

    bool acceptedHeader = false;
    bool ended = false;
    std::string line;
    std::string damageError;
    for (std::uint64_t lineNumber = 1;; ++lineNumber) {
      LineKind lineKind = LineKind::End;
      if (!typed) {
        try {
          lineKind = lines.Read(line);
        } catch (const std::runtime_error& error) {
          // An input failure is not record damage: it keeps the old refusal, with no summary.
          throw std::runtime_error("line " + std::to_string(lineNumber) + ": " + error.what());
        }
        if (lineKind == LineKind::PartialTail || lineKind == LineKind::End) {
          summary.partialTail = lineKind == LineKind::PartialTail;
          break;
        }
      }
      // The observers mutate as they validate, so a refused record is rolled back from
      // the facts it touched; no copy of the valid prefix is taken.
      bool frameTransaction = false;
      bool peaksTransaction = false;
      bool publishSample = false;
      std::optional<JsonNode> pendingSessionContext;
      bool pendingSessionContextTooLarge = false;
      TypedRefusal refusal = TypedRefusal::None;
      const auto refuseRecord = [&](const std::string& text) {
        if (frameTransaction) {
          frameStages->RollbackRecord();
        }
        if (peaksTransaction) {
          peaks->RollbackRecord();
        }
        summary.damagedLine = lineNumber;
        summary.damage = text;
        summary.refusalStatus = !typed            ? "damaged"
          : refusal == TypedRefusal::ReaderFailed ? "reader-failed"
          : refusal == TypedRefusal::NotSupported ? "not-supported"
          : refusal == TypedRefusal::Damaged      ? "damaged"
                                                  : "contradictory";
        damageError = std::string(typed ? "frame " : "line ") + std::to_string(lineNumber) + ": " + text;
      };
      const auto refuseAllocation = [&] {
        if (!acceptedHeader && !typed) {
          throw std::runtime_error("line " + std::to_string(lineNumber) + ": cannot allocate");
        }
        refusal = TypedRefusal::ReaderFailed;
        refuseRecord("cannot allocate");
      };
      try {
        JsonNode record;
        if (typed) {
          if (ended) {
            // Past a valid typed End nothing is decoded: one probed byte already
            // contradicts the terminal record, whatever frame it would have begun
            // (unknown identifier, wrong digest and out-of-bounds claim included).
            // A clean end with no byte stands as the completed file; a failed
            // reading that delivered nothing keeps its own reader-failed class,
            // and a failed reading that delivered the byte contradicts like any
            // byte after the terminal record.
            std::array<std::uint8_t, 1> probe{};
            const auto probeRead = ReadTypedFile(input, probe);
            if (probeRead.bytesDelivered != 0) {
              refusal = TypedRefusal::Contradictory;
              throw std::runtime_error("record follows the terminal record");
            }
            if (probeRead.outcome == TypedFileReadOutcome::ReadFailed) {
              refusal = TypedRefusal::ReaderFailed;
              throw std::runtime_error("cannot read typed recording frame");
            }
            break;
          }
          record = frames.Read(summary.partialTail, refusal);
          if (record.kind == Kind::Null) {
            break;
          }
        } else {
          if (lineKind == LineKind::Oversized) {
            throw std::runtime_error("record exceeds the 16 MiB record limit");
          }
          record = ReadRecord(line);
        }
        const auto type = record.String("type");
        if (!acceptedHeader) {
          if (type != "session" || record.Get("metadata") == nullptr || record.Get("metadata")->kind != Kind::Object) {
            throw std::runtime_error("first complete line must be a session header");
          }
          const auto* format = record.Get("format");
          if (format == nullptr || format->kind != Kind::Number || format->text != "1") {
            throw std::runtime_error("unsupported recording format; expected version 1");
          }
          acceptedHeader = true;
          output << (typed ? online::ToJson(record) : line) << '\n';
          continue;
        }
        if (ended) {
          throw std::runtime_error("record follows the terminal record");
        }

        const bool sample = type == "sample";
        if (!sample && type != "end") {
          throw std::runtime_error("expected a sample or terminal record");
        }
        const auto sequence = Unsigned(
          Require(record.Get("sequence"), Kind::String, "record sequence must be a decimal string"), "sequence"
        );
        if (sequence < summary.lastSequence || (sample && sequence == summary.lastSequence)) {
          throw std::runtime_error(
            "sequence " + std::to_string(sequence) + " does not follow " + std::to_string(summary.lastSequence)
          );
        }
        if (sample) {
          const auto position = PositionOf(record);
          const bool context = selection.IncludesContext(sequence, position.session);
          const bool selectedPosition = context && selection.IncludesTick(position.tick) &&
            (!selection.segment || selection.segment == position.segment);
          if (
            summary.sessionContext.kind == Kind::Null && (!selection.session || selection.session == position.session)
          ) {
            if (
              const auto* const setup = position.raw.Get("sessionContext");
              setup != nullptr && setup->kind != Kind::Null
            ) {
              const auto& value = Require(setup, Kind::Object, "session context needs an object");
              if (online::ToJson(value).size() <= kMaxSessionContextBytes) {
                pendingSessionContext = online::JsonObject({
                  {"session", position.session ? Integer(*position.session) : JsonNode{}},
                  {"sequence", Integer(sequence)},
                  {"values", value},
                });
              } else {
                pendingSessionContextTooLarge = true;
              }
            }
          }
          const auto* const windowTrace = position.raw.Get("inputWindowTrace");
          const auto* const frameTrace = position.raw.Get("inputFrameTrace");
          const bool observesFrames = frameStages && frameTrace != nullptr && frameTrace->kind != Kind::Null;
          if (frameStages) {
            frameStages->BeginRecord();
            frameTransaction = true;
          }
          if (peaks && (observesFrames || position.metrics != nullptr)) {
            peaks->BeginRecord();
            peaksTransaction = true;
          }
          const auto camera =
            peaks ? cameraTimeline.Observe(position.raw.Get("cameraTrace"), sequence) : CameraWindow{};
          const PeakSample samplePosition{
            sequence, position.tick, position.session, position.segment, position.replay, peaks ? &camera : nullptr
          };
          if (frameStages) {
            if (selection.frameStages) {
              frameStages->ObserveWindow(windowTrace, selection, selectedPosition);
            }
            frameStages->Observe(frameTrace, selection, context, samplePosition, peaks ? &*peaks : nullptr);
          }
          const bool matched =
            selectedPosition && (!selection.inputId || ContainsInput(position.raw, *selection.inputId));
          if (peaks && matched && position.metrics != nullptr) {
            peaks->ObserveSample(*position.metrics, samplePosition);
          }
          if (pendingSessionContext) {
            summary.sessionContext = std::move(*pendingSessionContext);
          }
          summary.sessionContextTooLarge |= pendingSessionContextTooLarge;
          ++summary.samples;
          summary.metricSamples += position.metrics != nullptr;
          summary.menu += !position.tick;
          summary.RecordReplay(position);
          if (matched) {
            if (summary.matched++ == 0) {
              summary.firstMatched = position.value;
            }
            summary.lastMatched = position.value;
            publishSample = true;
          }
        } else {
          ended = true;
          summary.complete = !typed || record.Bool("clean");
        }
        summary.RecordGap(sequence, sample);
        // Admission is complete only here: every validation of this record,
        // observers included, has passed, so the journaled facts are kept and
        // a refused record's facts were rolled back instead of committed.
        if (frameTransaction) {
          frameStages->CommitRecord();
          frameTransaction = false;
        }
        if (peaksTransaction) {
          peaks->CommitRecord();
          peaksTransaction = false;
        }
        if (publishSample && summary.emitted < selection.limit) {
          output << (typed ? online::ToJson(record) : line) << '\n';
          ++summary.emitted;
        }
      } catch (const std::runtime_error& error) {
        if (!acceptedHeader && !typed) {
          throw std::runtime_error("line " + std::to_string(lineNumber) + ": " + error.what());
        }
        refuseRecord(error.what());
        break;
      } catch (const std::bad_alloc&) {
        // Intrinsic allocation failure takes the reader-failed disposition like
        // a failed reading; emitting the refused summary is what remains
        // possible when the sink itself can still be written to.
        refuseAllocation();
        break;
      } catch (const std::length_error&) {
        refuseAllocation();
        break;
      }
    }
    if (!acceptedHeader && !summary.partialTail && damageError.empty()) {
      throw std::runtime_error("file contains no session header");
    }
    auto result = summary.ToJson(selection.frameStages ? &*frameStages : nullptr);
    if (peaks) {
      result.members.emplace_back("peaks", peaks->Summary(frameStages->EffectsWithoutQueue()));
    }
    output << online::ToJson(result) << '\n';
    if (!output) {
      throw std::runtime_error("cannot write inspection output");
    }
    if (!damageError.empty()) {
      output.flush();
      if (!output) {
        throw std::runtime_error("cannot write inspection output");
      }
      throw std::runtime_error(damageError);
    }
  }
} // namespace scfa::performance
