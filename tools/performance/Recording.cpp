// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "Recording.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <istream>
#include <ostream>
#include <stdexcept>
#include <string_view>
#include <system_error>
#include <utility>

#include "CameraTimeline.h"
#include "FrameStages.h"
#include "JsonFields.h"
#include "Peaks.h"
#include "TypedRecording.h"
#include "../../src/moho/telemetry/PerformanceRecordingFamily.h"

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
        std::istream& input,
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
            mInput.read(mBlock.data(), static_cast<std::streamsize>(mBlock.size()));
            if (mInput.bad() || (mInput.fail() && !mInput.eof())) {
              throw std::runtime_error("cannot read recording");
            }
            mRemaining = {mBlock.data(), static_cast<std::size_t>(mInput.gcount())};
            if (mRemaining.empty()) {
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
      std::istream& mInput;
      std::array<char, 64U * 1024U> mBlock;
      std::string_view mRemaining;
    };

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
              partialTail  ? "partial-tail"
                : complete ? "complete"
                           : "interrupted"
            )},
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

  bool Selection::IncludesContext(
    const std::uint64_t sequence,
    const std::optional<std::uint64_t> gameSession
  ) const
  {
    return (!session || session == gameSession) && (!fromSequence || *fromSequence <= sequence) &&
      (!toSequence || sequence <= *toSequence);
  }

  bool Selection::IncludesTick(
    const std::optional<std::int64_t> tick
  ) const
  {
    return (!menu || !tick) && (!fromTick || (tick && *fromTick <= *tick)) && (!toTick || (tick && *tick <= *toTick));
  }

  void Inspect(
    std::istream& input,
    std::ostream& output,
    const Selection& selection,
    const std::filesystem::path& folder
  )
  {
    namespace wire = moho::perfpanel::recording;
    std::array<std::uint8_t, wire::kFamilyPrefixBytes> prefix{};
    input.read(reinterpret_cast<char*>(prefix.data()), static_cast<std::streamsize>(prefix.size()));
    if (input.bad() || (input.fail() && !input.eof())) {
      throw std::runtime_error("cannot read recording");
    }
    const std::span initial(prefix.data(), static_cast<std::size_t>(input.gcount()));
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
    for (std::uint64_t lineNumber = 1;; ++lineNumber) {
      try {
        JsonNode record;
        if (typed) {
          record = frames.Read(summary.partialTail);
          if (record.kind == Kind::Null) {
            break;
          }
        } else {
          const auto lineKind = lines.Read(line);
          if (lineKind == LineKind::PartialTail || lineKind == LineKind::End) {
            summary.partialTail = lineKind == LineKind::PartialTail;
            break;
          }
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
          if (
            summary.sessionContext.kind == Kind::Null && (!selection.session || selection.session == position.session)
          ) {
            if (
              const auto* const setup = position.raw.Get("sessionContext");
              setup != nullptr && setup->kind != Kind::Null
            ) {
              const auto& value = Require(setup, Kind::Object, "session context needs an object");
              if (online::ToJson(value).size() <= kMaxSessionContextBytes) {
                summary.sessionContext = online::JsonObject({
                  {"session", position.session ? Integer(*position.session) : JsonNode{}},
                  {"sequence", Integer(sequence)},
                  {"values", value},
                });
              } else {
                summary.sessionContextTooLarge = true;
              }
            }
          }
          const auto camera =
            peaks ? cameraTimeline.Observe(position.raw.Get("cameraTrace"), sequence) : CameraWindow{};
          const PeakSample samplePosition{
            sequence, position.tick, position.session, position.segment, position.replay, peaks ? &camera : nullptr
          };
          const bool context = selection.IncludesContext(sequence, position.session);
          const bool selectedPosition = context && selection.IncludesTick(position.tick) &&
            (!selection.segment || selection.segment == position.segment);
          if (frameStages) {
            if (selection.frameStages) {
              frameStages->ObserveWindow(position.raw.Get("inputWindowTrace"), selection, selectedPosition);
            }
            frameStages->Observe(
              position.raw.Get("inputFrameTrace"), selection, context, samplePosition, peaks ? &*peaks : nullptr
            );
          }
          ++summary.samples;
          summary.metricSamples += position.metrics != nullptr;
          summary.menu += !position.tick;
          summary.RecordReplay(position);
          if (selectedPosition && (!selection.inputId || ContainsInput(position.raw, *selection.inputId))) {
            if (summary.matched++ == 0) {
              summary.firstMatched = position.value;
            }
            summary.lastMatched = position.value;
            if (peaks && position.metrics != nullptr) {
              peaks->ObserveSample(*position.metrics, samplePosition);
            }
            if (summary.emitted < selection.limit) {
              output << (typed ? online::ToJson(record) : line) << '\n';
              ++summary.emitted;
            }
          }
        } else {
          ended = true;
          summary.complete = !typed || record.Bool("clean");
        }
        summary.RecordGap(sequence, sample);
      } catch (const std::runtime_error& error) {
        throw std::runtime_error(
          std::string(typed ? "frame " : "line ") + std::to_string(lineNumber) + ": " + error.what()
        );
      }
    }
    if (!acceptedHeader && !summary.partialTail) {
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
  }
} // namespace scfa::performance
