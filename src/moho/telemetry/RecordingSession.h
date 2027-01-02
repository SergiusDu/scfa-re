// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "moho/render/PerformanceWords.h"
#include "moho/telemetry/RecordingSampleSchedule.h"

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
  void UpdateRecording(const CWldSession* session);
  [[nodiscard]] bool HasRecording() noexcept;
  [[nodiscard]] bool RecordingAcceptsSamples() noexcept;
  [[nodiscard]] bool RecordsSession(const CWldSession* session) noexcept;
  [[nodiscard]] bool RecordingIsFinal(const CWldSession* session) noexcept;
  [[nodiscard]] const std::string& RecordingPath() noexcept;
  [[nodiscard]] const std::string& RecordingStatus() noexcept;
  /** @brief The status as the panel shows it, in the panel's language: the stored head through `say`, then the detail,
   * if any. */
  [[nodiscard]] std::string RecordingStatusText(const Words& say);
  [[nodiscard]] bool RecordingFailed() noexcept;
  [[nodiscard]] RecordingSampleSchedule::Decision PlanRecordingSample(double now, bool final) noexcept;
  void SubmitRecordingSample(
    const CWldSession* session,
    std::uint32_t presentSerial,
    double now,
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
