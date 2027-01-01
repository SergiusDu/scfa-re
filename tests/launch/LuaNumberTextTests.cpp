// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include "platform/NumberText.h"

#include <bit>
#include <cerrno>
#include <cstdint>
#include <string_view>
#include <gtest/gtest.h>

namespace
{
  TEST(
    LuaNumberText,
    ReadsWindowsValuesAndEndPositions
  )
  {
    constexpr struct
    {
      const char* source;
      std::uint64_t bits;
      std::ptrdiff_t consumed;
    } numbers[]{
      {" \t+12.5rest", 0x4029000000000000ull, 7},
      {"0x1.fp3?", 0x402F000000000000ull, 7},
      {"-0", 0x8000000000000000ull, 2},
      {"-1e-5000", 0x8000000000000000ull, 8},
      {"1e5000", 0x7FF0000000000000ull, 6},
      {"-INFINITY!", 0xFFF0000000000000ull, 9},
      {"-nAn(item)", 0xFFFFFFFFFFFFFFFFull, 10},
      {"nan(IND)", 0xFFF8000000000000ull, 8},
      {"-nan(snan)", 0xFFF0000000000001ull, 10},
      {"nan(unfinished", 0x7FFFFFFFFFFFFFFFull, 3},
      {"0x.", 0x0000000000000000ull, 1},
      {" +-1", 0x0000000000000000ull, 0},
      {"1e", 0x3FF0000000000000ull, 1},
      {"1e+", 0x3FF0000000000000ull, 1},
      {"0x", 0x0000000000000000ull, 1},
      {"0xg", 0x0000000000000000ull, 1},
      {"0x.p1", 0x0000000000000000ull, 1},
      {"1.", 0x3FF0000000000000ull, 2},
      {".5", 0x3FE0000000000000ull, 2},
      {".", 0x0000000000000000ull, 0},
      {"inf", 0x7FF0000000000000ull, 3},
      {"infinity", 0x7FF0000000000000ull, 8},
      {"infin", 0x7FF0000000000000ull, 3},
      {"5e-324", 0x0000000000000001ull, 6},
    };
    for (const auto& number : numbers) {
      SCOPED_TRACE(number.source);
      char* end = nullptr;
      EXPECT_EQ(std::bit_cast<std::uint64_t>(platform::ReadNumber(number.source, &end)), number.bits);
      EXPECT_EQ(end, number.source + number.consumed);
    }
  }

  TEST(
    LuaNumberText,
    RangeSetsErrnoAsThePinnedParserDecides
  )
  {
    constexpr struct
    {
      const char* source;
      std::uint64_t bits;
      int error;
    } numbers[]{
      {"5e-324", 0x0000000000000001ull, EINVAL}, // a denormal result is in range
      {"1e-5000", 0x0000000000000000ull, ERANGE},
      {"-1e-5000", 0x8000000000000000ull, ERANGE},
      {"1e5000", 0x7FF0000000000000ull, ERANGE},
      {"0e999", 0x0000000000000000ull, EINVAL}, // zero spelling, whatever the exponent
      {"inf", 0x7FF0000000000000ull, EINVAL},
      {"1.5", 0x3FF8000000000000ull, EINVAL},
    };
    for (const auto& number : numbers) {
      SCOPED_TRACE(number.source);
      errno = EINVAL;
      EXPECT_EQ(std::bit_cast<std::uint64_t>(platform::ReadNumber(number.source)), number.bits);
      EXPECT_EQ(errno, number.error);
    }
  }

  TEST(
    LuaNumberText,
    WritesWindowsFormattingAndTruncation
  )
  {
    constexpr struct
    {
      const char* format;
      double value;
      const char* expected;
    } numbers[]{
      {"%.14g", static_cast<double>(0.1f), "0.10000000149012"},
      {"%+#012.4g", 1000, "+0000001000."},
      {"%+#010.4g", 0.00125, "+00.001250"},
      {"%#.4G", 1e20, "1.000E+20"},
      {"%10.2f", -0.0, "     -0.00"},
      {"%+09.2F", std::bit_cast<double>(0x7FF0000000000000ull), "     +INF"},
      {"%-12G", std::bit_cast<double>(0xFFF8000000000000ull), "-NAN(IND)   "},
      {"%e", std::bit_cast<double>(0x7FF0000000000001ull), "nan(snan)"},
      {"%.0f", 2.5, "2"},
      {"%#.0e", 8.0, "8.e+00"},
    };
    for (const auto& number : numbers) {
      SCOPED_TRACE(number.format);
      char output[64];
      char truncated[5];
      const std::string_view expected(number.expected);
      EXPECT_EQ(platform::WriteNumber(output, sizeof(output), number.format, number.value), expected.size());
      EXPECT_EQ(std::string_view(output), expected);
      EXPECT_EQ(
        platform::WriteNumber(truncated, sizeof(truncated), number.format, number.value), expected.size()
      );
      EXPECT_EQ(std::string_view(truncated), expected.substr(0, sizeof(truncated) - 1));
    }
  }
} // namespace
