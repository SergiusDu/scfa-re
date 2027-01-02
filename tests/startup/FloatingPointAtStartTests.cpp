// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "platform/FpControl.h"
#include "platform/PlatformDefines.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <ios>
#include <ostream>
#include <thread>

namespace
{
  /** How the calling thread computes. */
  struct Control
  {
    std::uint32_t x87 = 0; ///< its control word, 0 on a processor without x87
    std::uint32_t vector = 0; ///< MXCSR, FPCR on ARM64

    bool operator==(const Control&) const = default;
  };

  Control ControlOfThisThread()
  {
    Control control;
#if SCFA_ARCH_X86 || SCFA_ARCH_X64
    std::uint16_t word = 0;
    __asm__ __volatile__("fnstcw %0" : "=m"(word));
    control.x87 = word;
    control.vector = platform::ReadMxcsr() & platform::kMxcsrControlMask; // the rest is what has happened
#else
    control.vector = static_cast<std::uint32_t>(platform::ReadFpcr());
#endif
    return control;
  }

  void PrintTo(const Control& control, std::ostream* const out)
  {
    *out << std::hex << "x87 " << control.x87 << ", vector " << control.vector << std::dec;
  }

  /** What Windows starts a thread with, and what the simulation counts on everywhere: 53 bits in the x87, to the nearest,
   * each exception masked, small numbers kept. src/platform/posix/FpEnvPosix.cpp sets it on Linux. */
#if SCFA_ARCH_X86 || SCFA_ARCH_X64
  constexpr Control kExpected{.x87 = 0x027F, .vector = platform::kSimMxcsr};
#else
  constexpr Control kExpected{.vector = static_cast<std::uint32_t>(platform::kSimFpcr)};
#endif

  const Control gInInitializer = ControlOfThisThread();
} // namespace

TEST(FloatingPointAtStart, OfTheFirstThread)
{
  EXPECT_EQ(gInInitializer, kExpected);
  EXPECT_EQ(ControlOfThisThread(), kExpected);
}

TEST(FloatingPointAtStart, OfALaterThread)
{
  Control later;
  std::thread([&later] {
    later = ControlOfThisThread();
  }).join();
  EXPECT_EQ(later, kExpected);
}
