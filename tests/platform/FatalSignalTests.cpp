// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// A test that links nothing of the engine says too in which function a fault stopped it:
// platform/posix/FatalSignals.cpp and platform/windows/FaultStack.cpp.

#include <cstdlib>
#include <gtest/gtest.h>

#include "platform/PlatformDefines.h"

namespace
{
  /// The fault is at its first instruction: the byte before is in no function, or in another one. The number behind it
  /// is for a linker that makes one function of two equal ones, and one name.
  [[gnu::naked, gnu::noinline]] void StopsAtOnce()
  {
#if SCFA_ARCH_ARM64
    asm("udf #0x5354");
#else
    asm("ud2\n .long 0x53544F50");
#endif
  }

  /// abort() is its last instruction: the address in the stack is that of what follows it in the program.
  [[noreturn, gnu::noinline]] void GivesUp()
  {
    std::abort();
  }
} // namespace

TEST(
  FatalSignalsDeathTest,
  TheStackNamesTheFunction
)
{
  EXPECT_DEATH(StopsAtOnce(), "StopsAtOnce");
  EXPECT_DEATH(GivesUp(), "GivesUp");
}
