// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// For the recorder and the consumers that cmake/ScfaPerformanceRecordingSchema.cmake names only: never the simulation.
#ifndef SCFA_PERFORMANCE_RECORDER_CONSUMER
#error "Starts the recorder: for _consumers in cmake/ScfaPerformanceRecordingSchema.cmake alone, never the simulation."
#endif

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "moho/telemetry/core/schedule/RecordingSampleSchedule.h"

namespace moho
{
  class CWldSession;
}

namespace moho::perfpanel
{
  struct Reading;
}

namespace moho::perfpanel::telemetry
{
  enum class RecordingAction
  {
    Start,
    Stop,
    CopyPath,
    Status
  };

  /** @brief Applies a panel or console request on the window owner. */
  void RequestRecordingAction(
    RecordingAction action,
    const CWldSession* session,
    unsigned logicalProcessors,
    std::optional<RecordingSampleRate> rate = {}
  );
  /**
   * @brief Applies the session change of one pass. `now` is that pass's one steady reading, shared
   * with the bind it may make; empty means this adapter reads the clock at the bind itself, for a
   * caller that plans nothing else in the pass.
   */
  void UpdateRecording(const CWldSession* session, std::optional<RecordingSampleSchedule::SteadyNanoseconds> now = {});
  /** @brief The one steady-clock reading of a pass, in nanoseconds: the adapter's only clock read. */
  [[nodiscard]] RecordingSampleSchedule::SteadyNanoseconds RecordingNowNanoseconds() noexcept;
  [[nodiscard]] bool HasRecording() noexcept;
  [[nodiscard]] bool RecordingAcceptsSamples() noexcept;
  [[nodiscard]] bool RecordsSession(const CWldSession* session) noexcept;
  /**
   * @brief Marks that the bound session's final sample stands collected outside the adapter — its
   * reading and its captured position whole — kept for the submit that follows the world's drain:
   * while marked, a session change in `UpdateRecording` does not close the writer under it. The
   * final submit of that sample clears the mark.
   */
  void PreserveFinalOffer(bool preserved) noexcept;
  [[nodiscard]] bool RecordingIsFinal(const CWldSession* session) noexcept;
  [[nodiscard]] const std::string& RecordingPath() noexcept;
  [[nodiscard]] const std::string& RecordingStatus() noexcept;
  /** @brief The head of the status, as a view of the owner's string: the panel puts it through its words itself. */
  [[nodiscard]] std::string_view RecordingStatusHead() noexcept;
  /** @brief The detail after the head, or empty if there is none, as a view of the owner's string. */
  [[nodiscard]] std::string_view RecordingStatusDetail() noexcept;
  [[nodiscard]] bool RecordingFailed() noexcept;
  [[nodiscard]] RecordingSampleSchedule::Decision
  PlanRecordingSample(RecordingSampleSchedule::SteadyNanoseconds now, bool final) noexcept;
  /**
   * @brief The position of one sample, captured whole at its collection: the tick its beats had
   * applied, the applied replay segment and sim generation behind it, and its present serial.
   * Plain values, owned by the caller — a submit after the world's teardown drain files these,
   * never a re-read of the session or of a requested seek. The generation is carried here for
   * the identity's own sake; the file's position has no field for it yet (the full format owns
   * that change). One per sample: read by the submit that follows its collection.
   */
  struct CapturedRecordingSample
  {
    std::optional<std::int32_t> gameTick{};
    std::uint64_t replaySegment = 0;
    std::uint64_t replayGeneration = 0;
    std::uint32_t presentSerial = 0;
    bool playingReplay = false;
  };

  /**
   * @brief Captures a sample's position from the session as it stands in this pass — no clock
   * read, no allocation, nothing that can fail. `outgoingReplay` reads the ended replay's
   * applied identity, for a capture taken after the teardown reset alone; a capture taken
   * before it reads the live applied identity and needs no such naming.
   */
  [[nodiscard]] CapturedRecordingSample CaptureRecordingSample(
    const CWldSession* session,
    std::uint32_t presentSerial,
    bool outgoingReplay
  ) noexcept;
  /**
   * @brief Consumes one offer for the bound session with its captured position. The persisted
   * moment is the decision's own, never a second reading. An offer from any other session, or
   * with none, is refused before any recorder state moves, so an unrelated final offer cannot
   * stop or complete the bound recording. At a final submit the session's post-drain facts are
   * noted apart as the closing observation; they never overwrite the capture filed here.
   */
  void SubmitCapturedRecordingSample(
    const CWldSession* session,
    RecordingSampleSchedule::Decision decision,
    Reading* reading,
    bool keepReading,
    bool final,
    bool finalCollectionFailed,
    CapturedRecordingSample capture,
    bool outgoingReplay = false
  );
  /**
   * @brief Consumes one offer for the bound session, capturing its position in this call. For an
   * offer collected and filed in one pass — no drain stands between collection and this call.
   */
  void SubmitRecordingSample(
    const CWldSession* session,
    std::uint32_t presentSerial,
    RecordingSampleSchedule::Decision decision,
    Reading* reading,
    bool keepReading,
    bool final,
    bool finalCollectionFailed = false,
    bool outgoingReplay = false
  );
  void FinishRecording() noexcept;
  void ReportRecording(const char* message, const std::string& detail);
} // namespace moho::perfpanel::telemetry
