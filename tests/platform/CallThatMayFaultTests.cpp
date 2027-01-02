// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076

#include "platform/windows/CallThatMayFault.h"

#include <gtest/gtest.h>

#include <windows.h>

using platform::windows::FaultOf;
using platform::windows::TakenFaults;

namespace
{
  int gUnwound = 0;

  /** Reads the first page of memory, which no program has. */
  __attribute__((noinline)) int ReadNothing()
  {
    const volatile int* const nothing = reinterpret_cast<const int*>(16);
    return *nothing;
  }

  constexpr DWORD kOwnCode = 0xE0000001;
} // namespace

TEST(CallThatMayFault, AnOrdinaryCallRunsOnce)
{
  int runs = 0;
  EXPECT_EQ(FaultOf(TakenFaults::AccessViolation, [&] { ++runs; }), 0U);
  EXPECT_EQ(runs, 1);
}

TEST(CallThatMayFault, AFaultEndsTheCallAndNotTheProgram)
{
  // More than once: a list of handlers that is not put back shows in the next round.
  for (int round = 0; round < 3; ++round) {
    int before = 0;
    int behind = 0;
    const std::uint32_t fault = FaultOf(TakenFaults::AccessViolation, [&] {
      before = round + 1;
      behind = ReadNothing();
      behind = 1;
    });
    EXPECT_EQ(fault, static_cast<std::uint32_t>(EXCEPTION_ACCESS_VIOLATION));
    EXPECT_EQ(before, round + 1);
    EXPECT_EQ(behind, 0);
  }
}

TEST(CallThatMayFault, AnotherExceptionGoesToTheCallOutside)
{
  std::uint32_t inside = 1;
  const std::uint32_t outside = FaultOf(TakenFaults::All, [&] {
    inside = FaultOf(TakenFaults::AccessViolation, [] { ::RaiseException(kOwnCode, 0, 0, nullptr); });
    ++gUnwound; // never: the exception went past here
  });
  EXPECT_EQ(outside, kOwnCode);
  EXPECT_EQ(inside, 1U);
  EXPECT_EQ(gUnwound, 0);
  // And both have gone from the list of handlers.
  EXPECT_EQ(FaultOf(TakenFaults::AccessViolation, [] { (void)ReadNothing(); }),
    static_cast<std::uint32_t>(EXCEPTION_ACCESS_VIOLATION));
}

TEST(CallThatMayFault, TheInnerCallTakesItFirst)
{
  bool wentOn = false;
  EXPECT_EQ(
    FaultOf(
      TakenFaults::All,
      [&] {
        EXPECT_NE(FaultOf(TakenFaults::AccessViolation, [] { (void)ReadNothing(); }), 0U);
        wentOn = true;
      }
    ),
    0U
  );
  EXPECT_TRUE(wentOn);
}
