// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/telemetry/core/reading/PerformanceReadingValues.h"

namespace moho::perfpanel
{
  /**
   * The reading with its players told only by their place in it, and each name it waits for replaced by that
   * place, or cleared when the name is empty, unknown, or shared. Every other value stands as it was.
   */
  [[nodiscard]] Reading AnonymizePerformanceReading(const Reading& reading);
} // namespace moho::perfpanel
