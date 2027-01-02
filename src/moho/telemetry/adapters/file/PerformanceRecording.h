// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Inside the performance recorder only (cmake/ScfaPerformanceRecordingSchema.cmake).
#ifndef SCFA_PERFORMANCE_RECORDER_INSIDE
#error "An inner header of the performance recorder: use moho/telemetry/adapters/session/RecordingSession.h, or add there what you need."
#endif

#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>

#include "moho/telemetry/adapters/file/PerformanceRecordingFile.h"

namespace moho::perfpanel
{
  /** @brief Owns a performance recording and its bounded handoff to one file writer. */
  class PerformanceRecording
  {
  public:
    /**
     * @brief Start the writer thread for one recording.
     * @param beforeOpen called once, on the writer thread, just before the file is opened; empty in production. A
     * test point: it lets a test hold the writer before the real open while the producer side runs on. It must not
     * throw.
     */
    PerformanceRecording(std::filesystem::path path, RecordingBuild build, std::function<void()> beforeOpen = {});
    ~PerformanceRecording();

    PerformanceRecording(const PerformanceRecording&) = delete;
    PerformanceRecording& operator=(const PerformanceRecording&) = delete;

    /** @brief The window owner hands off a complete sample. A full queue ends acceptance. */
    [[nodiscard]] bool Submit(const Reading& reading, RecordingPosition position);
    [[nodiscard]] bool Submit(Reading&& reading, RecordingPosition position);

    /** @brief The window owner closes acceptance. The writer drains independently. */
    void Stop() noexcept;

    /**
     * @brief The window owner closes acceptance without its final sample.
     * @param cause why the final sample is missing; its sequence is taken from the samples handed over so far.
     * The writer drains what stands and ends the recording unclean, with this cause. Never blocks and does no I/O.
     */
    void StopUnclean(RecordingFileError cause) noexcept;

    /// Stop and drain the recording before application shutdown. The result stays available to the caller.
    void Finish() noexcept;

    [[nodiscard]] bool IsAccepting() const noexcept;
    [[nodiscard]] bool IsFinished() const noexcept;
    [[nodiscard]] std::optional<RecordingFileError> Error() const noexcept;
    [[nodiscard]] const std::filesystem::path& Path() const noexcept;

  private:
    struct State;
    std::unique_ptr<State> mState;
  };
} // namespace moho::perfpanel
