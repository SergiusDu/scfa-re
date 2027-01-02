// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: platform::UseBaselineCrtMath, which the client, headless and server mains
// call, turns the Windows x64 C runtime's FMA3 path off, so its math functions give the same bits on processors with
// and without FMA3.

#include "platform/FpControl.h"
#include "platform/NanSign.h"
#include "legacy/math/X87Math.h"

#include <gtest/gtest.h>

#include <bit>
#include <cmath>
#include <cstdint>

TEST(
  CrtMathPath,
  BaselinePathAfterUseBaselineCrtMath
)
{
#if SCFA_PLATFORM_WINDOWS && SCFA_ARCH_X64
  const int saved = _get_FMA3_enable();
  (void)_set_FMA3_enable(1);
  if (_get_FMA3_enable() == 0) {
    GTEST_SKIP() << "this processor has no FMA3, so the C runtime has only its baseline path";
  }
  platform::UseBaselineCrtMath();
  EXPECT_EQ(_get_FMA3_enable(), 0);
  (void)_set_FMA3_enable(saved);
#else
  GTEST_SKIP() << "only the Windows x64 C runtime has an FMA3 path";
#endif
}

TEST(
  CrtMathPath,
  StoredSpecialValuesUseTheEngine
)
{
  constexpr auto infinity = std::bit_cast<double>(0x7FF0000000000000ull);
  constexpr auto signedNaN = std::bit_cast<double>(0xFFF8000000001234ull);
  constexpr struct
  {
    double base;
    double exponent;
    std::uint64_t result;
  } powers[]{
    {-0.0, 3.0, 0x8000000000000000ull},
    {-0.0, -3.0, 0xFFF0000000000000ull},
    {-0.0, -2.0, 0x7FF0000000000000ull},
    {-infinity, -3.0, 0x8000000000000000ull},
    {-infinity, 3.0, 0xFFF0000000000000ull},
    {-1.0, infinity, 0x3FF0000000000000ull},
    {0.5, -infinity, 0x7FF0000000000000ull},
    {2.0, -infinity, 0},
    {signedNaN, 0.0, 0x3FF0000000000000ull},
    {1.0, signedNaN, 0x3FF0000000000000ull},
    {signedNaN, 2.0, 0xFFF8000000001234ull},
  };
  for (const auto& power : powers) {
    EXPECT_EQ(std::bit_cast<std::uint64_t>(fa::pow(power.base, power.exponent)), power.result);
  }
  EXPECT_EQ(std::bit_cast<std::uint64_t>(fa::asin(signedNaN)), 0xFFF8000000001234ull);
  EXPECT_EQ(
    std::bit_cast<std::uint64_t>(fa::asin(infinity)),
    std::bit_cast<std::uint64_t>(platform::kInvalidResult)
  );
}
