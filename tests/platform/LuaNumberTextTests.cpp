// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include "platform/NumberText.h"

#include <bit>
#include <cerrno>
#include <cstdint>
#include <string>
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
      {"9007199254740993", 0x4340000000000000ull, 16}, // the middle of two doubles goes to the even one
      {"9007199254740993.0000001", 0x4340000000000001ull, 24},
      {"0x1.00000000000008p0", 0x3FF0000000000000ull, 20},
      {"0x1.000000000000080001p0", 0x3FF0000000000001ull, 24},
      {"0x1p-1075", 0x0000000000000000ull, 9},
      {"0x1.0000000000001p-1075", 0x0000000000000001ull, 23},
      {"2.2250738585072011e-308", 0x000FFFFFFFFFFFFFull, 23},
      {"1.7976931348623158e308", 0x7FEFFFFFFFFFFFFFull, 22},
      {"1e99999999999999999999", 0x7FF0000000000000ull, 22},
      {"0e99999999999999999999", 0x0000000000000000ull, 22},
      {"1,5", 0x3FF0000000000000ull, 1},
    };
    for (const auto& number : numbers) {
      SCOPED_TRACE(number.source);
      char* end = nullptr;
      EXPECT_EQ(std::bit_cast<std::uint64_t>(platform::ReadNumber(number.source, &end)), number.bits);
      EXPECT_EQ(end, number.source + number.consumed);
    }
  }

  // Android's strtod takes an exponent past 19999 as 19999, and only a text as long as these shows it.
  TEST(
    LuaNumberText,
    ALongTextHasItsWholeExponent
  )
  {
    const std::string zeros(20'000, '0');
    const std::string middle = "100000000000000011102230246251565404236316680908203125"; // of 1 and the next double
    const struct
    {
      std::string source;
      std::uint64_t bits;
    } numbers[]{
      {"0." + zeros + "1e20001", 0x3FF0000000000000ull},
      {"1" + zeros + "e-20000", 0x3FF0000000000000ull},
      {middle + zeros + "e-20053", 0x3FF0000000000000ull},
      {middle + zeros + "1e-20054", 0x3FF0000000000001ull},
      {"0." + zeros + "1e40000", 0x7FF0000000000000ull},
      {"1" + zeros + "e-40000", 0x0000000000000000ull},
      {"0x0." + zeros + "1p80004", 0x3FF0000000000000ull},
    };
    for (const auto& number : numbers) {
      SCOPED_TRACE(number.source.substr(0, 60));
      char* end = nullptr;
      EXPECT_EQ(std::bit_cast<std::uint64_t>(platform::ReadNumber(number.source.c_str(), &end)), number.bits);
      EXPECT_EQ(end, number.source.c_str() + number.source.size());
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
      {"0x1p-1075", 0x0000000000000000ull, ERANGE},
      {"0x1p-1074", 0x0000000000000001ull, EINVAL},
      {"0x1.fffffffffffff8p1023", 0x7FF0000000000000ull, ERANGE},
      {"0x0p99999999999999999999", 0x0000000000000000ull, EINVAL},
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
      EXPECT_EQ(platform::WriteNumber(truncated, sizeof(truncated), number.format, number.value), expected.size());
      EXPECT_EQ(std::string_view(truncated), expected.substr(0, sizeof(truncated) - 1));
    }
  }
} // namespace
