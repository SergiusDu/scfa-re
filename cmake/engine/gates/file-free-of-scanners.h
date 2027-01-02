// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
// Takes a step on a file again while a virus scanner of Windows holds the file.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks

#pragma once

#include <chrono>
#include <thread>

namespace scfa::gates
{
  /**
   * Windows refuses to open, move or delete a file while a virus scanner reads it, which it does for a moment after each
   * new one: takes `step` again for up to 2 seconds, until it says that it was not refused.
   */
  template <typename Step>
  void WhenNoScannerReads(
    const Step& step
  )
  {
#ifdef _WIN32
    constexpr int kTries = 40;
#else
    constexpr int kTries = 0; // no other system refuses a reader's file
#endif
    for (int tries = 0; !step() && tries < kTries; ++tries) {
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
  }
} // namespace scfa::gates
