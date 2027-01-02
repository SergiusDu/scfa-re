// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Inside the performance recorder only (cmake/ScfaPerformanceRecordingSchema.cmake).
#ifndef SCFA_PERFORMANCE_RECORDER_INSIDE
#error "An inner header of the performance recorder: use moho/telemetry/RecordingSession.h, or add there what you need."
#endif

#include <cstdint>
#include <expected>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <system_error>

namespace flatbuffers
{
  template <bool>
  class FlatBufferBuilderImpl;
}

namespace moho::perfpanel
{
  struct Reading;

  struct RecordingBuild
  {
    struct Graphics
    {
      std::string api;
      std::string adapter;
      std::string driver;
      std::string featureLevel;
      std::string swapChain;
      std::uint32_t vendorId;
      std::uint32_t deviceId;
      std::uint64_t dedicatedBytes;
      std::uint64_t sharedBytes;
      bool softwareRenderer;
    };

    std::string engineCommit;
    std::string engineBuild;
    bool engineDirty = false;
    int dataVersion = 0;
    unsigned logicalProcessors = 0;
    unsigned metricsSamplePercent = 100;
    std::optional<Graphics> graphics{};
  };

  /** @brief Position and replay identity captured with one reading. */
  struct RecordingPosition
  {
    struct Replay
    {
      std::string kind{};
      std::string source{};
      std::string onlineId{};
      /// Local file only: the planned companion replay's file name in the recording's folder, fixed at bind
      /// for the whole match. A name, never a claim that the file exists or holds this match.
      std::optional<std::string> companionName{};
    };

    std::uint64_t elapsedNs = 0;
    std::uint64_t session = 0;
    std::uint64_t replaySegment = 0;
    std::optional<std::int32_t> gameTick{};
    std::optional<std::uint32_t> presentSerial{};
    std::optional<Replay> replay{};
    int gameVersion = 0;
    bool playingReplay = false;
  };

  enum class RecordingFileFailure
  {
    Open,
    Write,
    Close,
    InvalidPayload,
    Sequence,
    Stopped,
    QueueFull,
    ThreadStart,
    Collection,
  };

  struct RecordingFileError
  {
    RecordingFileFailure cause;
    std::uint64_t sequence = 0;
    std::error_code system;
  };

  /** @brief A writer for one append-only performance recording, owned by its caller. */
  class PerformanceRecordingFile
  {
  public:
    PerformanceRecordingFile(PerformanceRecordingFile&&) noexcept;
    ~PerformanceRecordingFile();
    PerformanceRecordingFile& operator=(PerformanceRecordingFile&&) = delete;

    /** @brief Create an exclusive new file and write its versioned session header. */
    [[nodiscard]] static std::expected<PerformanceRecordingFile, RecordingFileError>
    Open(const std::filesystem::path& path, const RecordingBuild& build = {});

    /** @brief Write one sample. The first expected sequence is 1. Higher numbers record gaps. */
    [[nodiscard]] std::expected<void, RecordingFileError>
    Append(std::uint64_t sequence, const Reading& reading, const RecordingPosition& position);

    /** @brief Write a clean terminal record. A higher final sequence records trailing gaps. */
    [[nodiscard]] std::expected<void, RecordingFileError> Finish(std::uint64_t finalSequence, bool clean = true);

  private:
    PerformanceRecordingFile();

    std::expected<void, RecordingFileError> WriteFrame(std::span<const std::uint8_t> bytes, std::uint64_t sequence);

    std::ofstream mFile;
    std::unique_ptr<flatbuffers::FlatBufferBuilderImpl<false>> mBuilder;
    std::uint64_t mLastSequence = 0;
  };
} // namespace moho::perfpanel
