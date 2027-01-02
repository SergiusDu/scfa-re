// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <memory>
#include <optional>
#include <string>

namespace moho
{
  struct SMatchRecording;
  enum class SessionReplayKind
  {
    LocalFile,
    Relay,
    Viewer
  };

  struct SessionReplayIdentity
  {
    SessionReplayKind kind;
    std::string source;
    /**
     * Added in our engine implementation (issue #1473): the session's own recording, for a local file or a
     * launcher's stream; null when watching. The reference certifies no more than `source`: whether a preserved
     * copy stands is the recording's preservation state, never this reference.
     */
    std::shared_ptr<const SMatchRecording> recording;
  };

  /**
   * @brief Copy the replay reference adopted by the ongoing session, if any.
   * @pre Called on the main thread.
   * @note A reference does not certify that a recording is finished or that a local file has been preserved.
   */
  [[nodiscard]] std::optional<SessionReplayIdentity> CurrentSessionReplayIdentity();
} // namespace moho
