// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation: the processor values alone, so that code which only holds them
// (a performance reading) need not include the port in Processors.h, which also reads them from the system.

#include <cstddef>
#include <string>
#include <vector>

namespace platform::processors
{
  /**
   * One processor as the system schedules it: a core, or one of the two threads of a core. Both only grow.
   */
  struct Time
  {
    double busy = 0.0; ///< seconds in which it worked, for any program or the system itself
    double all = 0.0;  ///< seconds in which it could have worked
  };

  /**
   * Processors that are alike.
   */
  struct Kind
  {
    std::string name;
    std::vector<std::size_t> members; ///< their places in ReadTimes()
  };
} // namespace platform::processors
