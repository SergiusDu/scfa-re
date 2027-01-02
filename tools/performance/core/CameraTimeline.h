// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <utility>

#include "core/JsonFields.h"

namespace scfa::performance
{
  struct CameraWindow
  {
    std::uint64_t firstRevision = 0;
    std::uint64_t lastRevision = 0;
    std::optional<double> nearDistance;
    std::optional<double> farDistance;
    std::optional<std::array<double, 3>> lastFocus;
    bool focusChanged = false;
    bool incomplete = false;
    bool mixedView = false;
  };

  class CameraTimeline
  {
  public:
    [[nodiscard]] CameraWindow Observe(const JsonNode* trace, std::uint64_t sequence);

  private:
    std::uint64_t mSequence = 0;
    std::uint64_t mRevision = 0;
    std::optional<double> mDistance;
    std::optional<std::array<double, 3>> mFocus;
    std::optional<std::pair<std::uint64_t, std::uint64_t>> mViewEpoch;
  };
} // namespace scfa::performance
