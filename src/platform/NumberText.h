// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "platform/PlatformDefines.h"

// Added in our engine implementation: numbers as texts, written and read as on Windows, on every platform.
//
// A script formats numbers with sprintf (tostring's "%.14g", string.format's e/E/f/g/G) and reads them with strtod.
// tools/mathsweep/NumberTextSweep.cpp compared Windows' C library with Linux' on every float, and the test
// NumberText.EveryFormGivesTheTextOfWindows compares every form that a script can ask for: finite numbers are alike.
//   - Writing: the x87 indefinite (0xFFF8000000000000) is "-nan(ind)" ("-NAN(IND)" for the upper-case conversions) on
//     Windows and "-nan" on Linux, and macOS writes each NaN without its sign. "%#.0f" and "%#.0e" put the point of the
//     number into the word on Windows: "n.an", "-.inf". "%05s" and "%05c" fill up with zeros there, on Linux with
//     spaces. "%#.0o" of 0 is empty on Android and "0" elsewhere.
//   - Reading: Windows reads "nan" (any case, optional sign) as 0x7FFFFFFFFFFFFFFF with the sign, "nan(ind)" as the
//     indefinite whatever the sign, "nan(snan)" as 0x7FF0000000000001 with the sign, and "nan(other n-chars)" as plain
//     "nan"; Linux gives its default quiet NaN.
//
// A whole number is read into a long, which has 32 bits on Windows and 64 elsewhere: atoi("5000000000") is 2147483647
// there and 705032704 on Linux, and strtoul("-1", nullptr, 16) is 4294967295 or 18446744073709551615. Of "0x" without a
// digit behind it Windows reads nothing, and others read the 0.
//
// All of these follow the locale of the process. It stays the C locale, in which every program starts: os.setlocale,
// which the game's start-up file has and no other script, takes no other (src/lua/LuaObjectIoLib.inl), and HoldCLocale
// keeps out what a library sets.

#include "platform/NanSign.h"

#include <algorithm>
#include <bit>
#include <cerrno>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <string_view>

#if SCFA_PLATFORM_MACOS
#include <xlocale.h> // strtod_l
#endif

#if SCFA_PLATFORM_LINUX // where SDL's X11 part changes the locale
#include <clocale>
#include <locale.h>
#endif

namespace platform
{
  /**
   * Keeps the C locale on this thread, whatever another thread sets for the program: on Linux SDL sets the player's own
   * for a moment on the main thread, whenever an input method starts. For a thread that computes or loads for the
   * simulation, and never for the main thread, whose input method needs the player's.
   */
  inline void HoldCLocale()
  {
#if SCFA_PLATFORM_LINUX // see above; no other system has a library that sets it
    static const locale_t c = ::newlocale(LC_ALL_MASK, "C", static_cast<locale_t>(nullptr));
    if (c != static_cast<locale_t>(nullptr)) {
      ::uselocale(c);
    }
#endif
  }

  /**
   * The form of one conversion of printf, "%" flags width [.precision] conversion, and what stands behind it.
   */
  struct SForm
  {
    bool leftAlign = false; // '-'
    bool zeros = false;     // '0'
    bool alternate = false; // '#'
    const char* sign = "";  // in front of a positive number: '+', ' ' or nothing
    int width = 0;
    int precision = -1; // none
    char conversion = '\0';
    const char* rest = "";
  };

  [[nodiscard]] inline SForm ReadForm(
    const char* const form
  )
  {
    SForm parts;
    const char* cursor = form + 1;
    for (; *cursor == '-' || *cursor == '+' || *cursor == ' ' || *cursor == '#' || *cursor == '0'; ++cursor) {
      parts.leftAlign = parts.leftAlign || *cursor == '-';
      parts.zeros = parts.zeros || *cursor == '0';
      parts.alternate = parts.alternate || *cursor == '#';
      if (*cursor == '+' || (*cursor == ' ' && *parts.sign == '\0')) {
        parts.sign = *cursor == '+' ? "+" : " ";
      }
    }
    const auto readDigits = [&cursor] {
      int number = 0;
      for (; *cursor >= '0' && *cursor <= '9'; ++cursor) {
        number = number * 10 + (*cursor - '0');
      }
      return number;
    };
    parts.width = readDigits();
    if (*cursor == '.') {
      ++cursor;
      parts.precision = readDigits();
    }
    parts.conversion = *cursor;
    parts.rest = *cursor != '\0' ? cursor + 1 : cursor;
    return parts;
  }

  // What a script's numbers are written with on every system: libc++. Reading uses it too on Windows and Linux. Two
  // systems read the magnitude with their own C library, in the C locale, to the same bits:
  //   - macOS exports std::from_chars for a floating number only from a newer release than the oldest that the game
  //     runs on.
  //   - Android's libc++ is compiled already and stands in the program itself. Its std::from_chars holds an `fnmul`,
  //     a product and a minus in one, and a program with the simulation may hold none on ARM64
  //     (cmake/engine/gates/check-nan-sign.cmake).
  // @see https://github.com/Draiget/scfa-re/blob/master/docs/platforms/build/windows-stack.md#lua-number-text
  namespace number_text
  {
    constexpr std::uint64_t kSign = std::uint64_t{1} << 63;
    constexpr std::uint64_t kInfinity = 0x7FF0000000000000ull;
    constexpr std::uint64_t kQuiet = 0x0008000000000000ull;
    constexpr int kLongestPart = 99; // two digits, the most that a form of Lua has for a width and a precision

#if SCFA_PLATFORM_MACOS || SCFA_PLATFORM_ANDROID
    // strtod with its point as ".", whatever the locale.
    inline double SystemStrtod(
      const char* const text,
      char** const end
    )
    {
#if SCFA_PLATFORM_MACOS
      return ::strtod_l(text, end, nullptr); // null is the C locale
#else
      return std::strtod(text, end); // no locale of Android has another point than "."
#endif
    }

    // David Gay's strtod, which Android has, takes each decimal exponent past 19999 as 19999. Only with about as many
    // digits is the number still finite and not zero, so no shorter text needs ReadLongDecimal.
    // @see https://android.googlesource.com/platform/bionic, libc/upstream-openbsd/lib/libc/gdtoa/strtod.c
    constexpr std::ptrdiff_t kLongDecimal = 19'000;

    // The magnitude of the decimal number between `at` and `end`, read from its first digits and the exponent that
    // fits them. The middle of two doubles has at most 767 digits, so of what stands behind more than those it only
    // counts whether it is zero.
    inline double ReadLongDecimal(
      const char* at,
      const char* const end
    )
    {
      constexpr std::size_t kDigits = 800;
      std::string digits;
      std::int64_t power = 0;
      bool behindPoint = false;
      bool rest = false;
      for (; at != end && *at != 'e' && *at != 'E'; ++at) {
        if (*at == '.') {
          behindPoint = true;
        } else if (digits.size() == kDigits) {
          rest = rest || *at != '0';
          power += behindPoint ? 0 : 1;
        } else {
          if (*at != '0' || !digits.empty()) {
            digits += *at;
          }
          power -= behindPoint ? 1 : 0;
        }
      }
      if (digits.empty()) {
        return 0.0;
      }
      if (rest) {
        digits += '1';
        --power;
      }
      if (at != end) {
        constexpr long long kFar = 1ll << 62; // further than any text has digits
        const int savedErrno = errno;
        power += std::clamp(std::strtoll(at + 1, nullptr, 10), -kFar, kFar);
        errno = savedErrno;
      }
      digits += 'e';
      digits += std::to_string(power);
      return SystemStrtod(digits.c_str(), nullptr);
    }

    // The magnitude with the system's reader in the C locale. Both readers give the one correctly rounded result, and
    // on the texts the caller passes they consume the same length: no sign and no leading blanks at `first`, and the
    // text ends at a zero byte, which is where `last` stands. For hex the caller passes the text after "0x", so the
    // reading starts two characters earlier, at the "0x" that the system's reader expects. Out of range is as the
    // pinned parser decides it: a number too large, or nonzero text that rounds to zero; an infinity spelled in the
    // text and a denormal result are in range. errno is put back as it was found, except that an out-of-range result
    // leaves ERANGE, as the caller sets it for the pinned parser's result_out_of_range.
    inline std::from_chars_result ParseMagnitude(
      const char* first,
      const char* last,
      double& value,
      std::chars_format format
    )
    {
      (void)last; // the zero byte at `last` ends the text
      const bool hex = format == std::chars_format::hex;
      const char* const start = hex ? first - 2 : first;
      const int savedErrno = errno;
      char* end = nullptr;
      double magnitude = SystemStrtod(start, &end);
      if (end == start || (hex && end - start < 2)) {
        errno = savedErrno;
        return {first, std::errc::invalid_argument};
      }
      const auto lower = [](const char c) {
        return c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c;
      };
      const bool spelledInfinity =
        end - start >= 3 && lower(start[0]) == 'i' && lower(start[1]) == 'n' && lower(start[2]) == 'f';
      if (!hex && end - start > kLongDecimal) {
        magnitude = ReadLongDecimal(start, end);
      }
      bool outOfRange = false;
      if (std::isinf(magnitude)) {
        outOfRange = !spelledInfinity;
      } else if (magnitude == 0.0) {
        // Zero spelling is in range; nonzero significand that rounded to zero is not.
        for (const char* at = start; at != end; ++at) {
          const char c = *at;
          if (hex ? (c == 'p' || c == 'P') : (c == 'e' || c == 'E')) {
            break;
          }
          if ((c >= '1' && c <= '9') || (hex && ((c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')))) {
            outOfRange = true;
            break;
          }
        }
      }
      errno = outOfRange ? ERANGE : savedErrno;
      value = magnitude;
      return {end, outOfRange ? std::errc::result_out_of_range : std::errc{}};
    }
#else
    inline std::from_chars_result ParseMagnitude(
      const char* first,
      const char* last,
      double& value,
      std::chars_format format
    )
    {
      return std::from_chars(first, last, value, format);
    }
#endif

    constexpr char LowerAscii(
      const char c
    )
    {
      return c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c;
    }

    inline char* AlternateForm(
      char* const first,
      char* const last,
      const int significantDigits
    )
    {
      char* const exponent = std::find(first, last, 'e');
      char* const point = std::find(first, exponent, '.');
      const bool addPoint = point == exponent;
      int digits = 0;
      for (const char* at = first; at != exponent; ++at) {
        if (*at != '.' && (*at != '0' || digits != 0)) {
          ++digits;
        }
      }
      digits = std::max(digits, 1);
      const int zeroes = std::max(significantDigits - digits, 0);
      const int extra = zeroes + static_cast<int>(addPoint);
      std::memmove(exponent + extra, exponent, static_cast<std::size_t>(last - exponent));
      if (addPoint) {
        *exponent = '.';
      }
      std::fill_n(exponent + static_cast<int>(addPoint), zeroes, '0');
      return last + extra;
    }
  } // namespace number_text

  /**
   * snprintf(out, capacity, form, value) for one floating conversion, with Windows' text of a NaN and an infinity.
   *
   * GUARDED(sim-parity): a NaN reads and prints as on Windows.
   * - **Place:** https://github.com/Draiget/scfa-re/blob/master/docs/platforms/data/text-and-numbers.md#nan-in-a-text
   * - **Differs:** Windows writes -nan(ind) where Linux writes -nan and macOS nan, writes n.an for the form %#.0f, and
   *   reads more spellings.
   * - **Right:** Windows' text and value.
   * - **Use:** platform::WriteNumber and ReadNumber for a script's numbers, NumberText and ReadFloat for the engine's
   * own
   * - **Never:** snprintf with %g for a number of a script; atof, strtod, strtof or sscanf.
   * - **Test:** LuaNanSign.TextAndBytesOfANumberAreThoseOfAPc, NumberText.ANaNIsReadAsOnWindows,
   *   NumberText.ANumberIsWrittenAsOnWindows, NumberText.EveryFormGivesTheTextOfWindows
   */
  inline int WriteNumber(
    char* const out,
    const std::size_t capacity,
    const char* const form,
    const double value
  )
  {
    const SForm parts = ReadForm(form);
    const char conversion = number_text::LowerAscii(parts.conversion);
    if (parts.width > number_text::kLongestPart || parts.precision > number_text::kLongestPart) {
      return -1;
    }
    std::chars_format notation = std::chars_format::general;
    int precision = parts.precision < 0 ? 6 : parts.precision;
    switch (conversion) {
    case 'e':
      notation = std::chars_format::scientific;
      break;
    case 'f':
      notation = std::chars_format::fixed;
      break;
    case 'g':
      precision = std::max(1, precision);
      break;
    default:
      return -1;
    }

    const std::uint64_t bits = std::bit_cast<std::uint64_t>(value);
    const std::uint64_t magnitude = bits & ~number_text::kSign;
    const bool negative = (bits & number_text::kSign) != 0;
    const bool finite = magnitude < number_text::kInfinity;
    // Windows puts the point that '#' asks for into the word, behind the first character, which the sign is, too.
    const bool pointInWord = !finite && parts.alternate && parts.precision == 0 && conversion != 'g';

    // 309 integer digits for the largest finite double, a point and up to 99 fractional digits.
    char digits[410];
    char* end = digits;
    if (finite) {
      const auto result =
        std::to_chars(digits, digits + sizeof(digits), std::bit_cast<double>(magnitude), notation, precision);
      if (result.ec != std::errc{}) {
        return -1;
      }
      end = result.ptr;
      if (parts.alternate) {
        end = number_text::AlternateForm(digits, end, conversion == 'g' ? precision : 0);
      }
    } else {
      std::string_view word = "nan";
      if (magnitude == number_text::kInfinity) {
        word = "inf";
      } else if (bits == (number_text::kSign | number_text::kInfinity | number_text::kQuiet)) {
        word = "nan(ind)";
      } else if ((magnitude & number_text::kQuiet) == 0) {
        word = "nan(snan)";
      }
      const std::size_t before = !pointInWord ? word.size() : negative ? 0u : 1u;
      end = std::copy_n(word.data(), before, digits);
      if (pointInWord) {
        *end++ = '.';
        end = std::copy(word.begin() + static_cast<std::ptrdiff_t>(before), word.end(), end);
      }
    }
    if (parts.conversion != conversion) {
      for (char* at = digits; at != end; ++at) {
        if (*at >= 'a' && *at <= 'z') {
          *at = static_cast<char>(*at - ('a' - 'A'));
        }
      }
    }

    const std::string_view sign = negative ? "-" : parts.sign;
    const int length = static_cast<int>(end - digits) + static_cast<int>(sign.size());
    const int padding = std::max(0, parts.width - length);
    // It drops the '0' flag only where it sees a letter.
    const bool zeros = !parts.leftAlign && parts.zeros && (finite || (pointInWord && negative));
    char formatted[sizeof(digits) + 1];
    char* dest = formatted;
    if (!parts.leftAlign && !zeros) {
      dest = std::fill_n(dest, padding, ' ');
    }
    dest = std::copy(sign.begin(), sign.end(), dest);
    if (zeros) {
      dest = std::fill_n(dest, padding, '0');
    }
    dest = std::copy(digits, end, dest);
    if (parts.leftAlign) {
      dest = std::fill_n(dest, padding, ' ');
    }
    const auto number = static_cast<std::size_t>(dest - formatted);
    const std::size_t rest = std::strlen(parts.rest);
    if (capacity > 0) {
      const std::size_t ofNumber = std::min(capacity - 1, number);
      const std::size_t ofRest = std::min(capacity - 1 - ofNumber, rest);
      std::copy_n(formatted, ofNumber, out);
      std::copy_n(parts.rest, ofRest, out + ofNumber);
      out[ofNumber + ofRest] = '\0';
    }
    return static_cast<int>(number + rest);
  }

  /**
   * snprintf(out, capacity, form, text) for one %s.
   *
   * GUARDED(sim-parity): a text that a script fills up with zeros has them on every system.
   * - **Place:**
   * https://github.com/Draiget/scfa-re/blob/master/docs/platforms/data/text-and-numbers.md#zeros-before-a-text
   * - **Differs:** a script's %05s of ab is 000ab on Windows, and three spaces and ab on Linux.
   * - **Right:** Windows' zeros.
   * - **Use:** platform::WriteText and WriteCharacter for a form that a script gives
   * - **Never:** snprintf with such a form.
   * - **Test:** NumberText.EveryFormGivesTheTextOfWindows, LuaNanSign.ATextIsFilledUpWithZeros
   */
  inline int WriteText(
    char* const out,
    const std::size_t capacity,
    const char* const form,
    const char* const text
  )
  {
#if !SCFA_PLATFORM_WINDOWS
    if (const SForm parts = ReadForm(form); parts.zeros && !parts.leftAlign) {
      std::size_t length = 0;
      while ((parts.precision < 0 || length < static_cast<std::size_t>(parts.precision)) && text[length] != '\0') {
        ++length;
      }
      const auto width = static_cast<std::size_t>(parts.width);
      const std::string whole = std::string(width > length ? width - length : 0u, '0') + std::string(text, length);
      return std::snprintf(out, capacity, "%s%s", whole.c_str(), parts.rest);
    }
#endif
    return std::snprintf(out, capacity, form, text);
  }

  /**
   * snprintf(out, capacity, form, character) for one %c.
   */
  inline int WriteCharacter(
    char* const out,
    const std::size_t capacity,
    const char* const form,
    const int character
  )
  {
#if !SCFA_PLATFORM_WINDOWS
    if (const SForm parts = ReadForm(form); parts.zeros && !parts.leftAlign) {
      const std::string zeros(parts.width > 1 ? static_cast<std::size_t>(parts.width - 1) : 0u, '0');
      return std::snprintf(out, capacity, "%s%c%s", zeros.c_str(), character, parts.rest);
    }
#endif
    return std::snprintf(out, capacity, form, character);
  }

  /**
   * snprintf(out, capacity, form, number) for one %o, %u, %x or %X.
   *
   * GUARDED(sim-parity): the octal form of 0 that a script asks for is the same on every system.
   * - **Place:**
   * https://github.com/Draiget/scfa-re/blob/master/docs/platforms/data/text-and-numbers.md#octal-zero-in-a-text
   * - **Differs:** a script's %#.0o of 0 is 0 on Windows, Linux and macOS, and an empty text on Android.
   * - **Right:** Windows' 0.
   * - **Use:** platform::WriteUnsigned for a form that a script gives
   * - **Never:** snprintf with such a form.
   * - **Test:** NumberText.EveryFormGivesTheTextOfWindows
   */
  inline int WriteUnsigned(
    char* const out,
    const std::size_t capacity,
    const char* const form,
    const unsigned int number
  )
  {
#if !SCFA_PLATFORM_WINDOWS
    if (
      const SForm parts = ReadForm(form);
      number == 0u && parts.conversion == 'o' && parts.alternate && parts.precision == 0
    ) {
      return std::snprintf(out, capacity, "%*s%s", parts.leftAlign ? -parts.width : parts.width, "0", parts.rest);
    }
#endif
    return std::snprintf(out, capacity, form, number);
  }

  /**
   * The text of one of the engine's own numbers: `form` holds one floating conversion and nothing else.
   */
  [[nodiscard]] inline std::string NumberText(
    const char* const form,
    const float value
  )
  {
    char text[64]; // "%f" of the largest float has 46 characters
    const int length = WriteNumber(text, sizeof(text), form, static_cast<double>(NanToPc(value)));
    return std::string(text, static_cast<std::size_t>(std::clamp(length, 0, static_cast<int>(sizeof(text)) - 1)));
  }

  /**
   * strtod(text, end), with Windows' NaN spellings and values: a number as a script holds it.
   */
  inline double ReadNumber(
    const char* const text,
    char** const end = nullptr
  )
  {
    const char* cursor = text;
    while (*cursor == ' ' || (*cursor >= '\t' && *cursor <= '\r')) {
      ++cursor;
    }
    const bool negative = *cursor == '-';
    if (*cursor == '+' || negative) {
      ++cursor;
    }

    using number_text::LowerAscii;
    if (LowerAscii(cursor[0]) == 'n' && LowerAscii(cursor[1]) == 'a' && LowerAscii(cursor[2]) == 'n') {
      cursor += 3;
      std::uint64_t bits = (number_text::kSign - 1) | (negative ? number_text::kSign : 0);
      if (*cursor == '(') {
        const char* close = cursor + 1;
        while ((*close >= '0' && *close <= '9') || (LowerAscii(*close) >= 'a' && LowerAscii(*close) <= 'z') ||
               *close == '_') {
          ++close;
        }
        if (*close == ')') {
          const std::string_view payload(cursor + 1, static_cast<std::size_t>(close - cursor - 1));
          const auto is = [payload](const std::string_view word) {
            return std::ranges::equal(payload, word, {}, LowerAscii);
          };
          if (is("ind")) {
            bits = number_text::kSign | number_text::kInfinity | number_text::kQuiet;
          } else if (is("snan")) {
            bits = number_text::kInfinity | 1 | (negative ? number_text::kSign : 0);
          }
          cursor = close + 1;
        }
      }
      if (end != nullptr) {
        *end = const_cast<char*>(cursor);
      }
      return std::bit_cast<double>(bits);
    }

    double magnitude = 0.0;
    std::from_chars_result result{text, std::errc::invalid_argument};
    if (*cursor != '+' && *cursor != '-') {
      const char* const last = cursor + std::strlen(cursor);
      if (
        last - cursor > 2 && cursor[0] == '0' && LowerAscii(cursor[1]) == 'x' &&
        (cursor[2] == '.' || (cursor[2] >= '0' && cursor[2] <= '9') ||
         (LowerAscii(cursor[2]) >= 'a' && LowerAscii(cursor[2]) <= 'f'))
      ) {
        result = number_text::ParseMagnitude(cursor + 2, last, magnitude, std::chars_format::hex);
      }
      if (result.ec == std::errc::invalid_argument) {
        result = number_text::ParseMagnitude(cursor, last, magnitude, std::chars_format::general);
      }
    }
    if (end != nullptr) {
      *end = const_cast<char*>(result.ec == std::errc::invalid_argument ? text : result.ptr);
    }
    if (result.ec == std::errc::invalid_argument) {
      return 0.0;
    }
    // Both parsers return the rounded magnitude on range errors.
    if (result.ec == std::errc::result_out_of_range) {
      errno = ERANGE;
    }
    return negative ? -magnitude : magnitude;
  }

  /**
   * atof(text) as the engine holds it.
   */
  [[nodiscard]] inline float ReadFloat(
    const char* const text
  )
  {
    return NanFromPc(static_cast<float>(ReadNumber(text)));
  }

  /**
   * Whether `text` starts with a prefix that Windows takes otherwise than other C libraries. It reads as 0, up to
   * `end`.
   *
   * GUARDED(sim-parity): a whole number in a text has 32 bits, and one outside them becomes the nearest.
   * - **Place:**
   *   https://github.com/Draiget/scfa-re/blob/master/docs/platforms/data/text-and-numbers.md#whole-number-in-a-text
   * - **Differs:** atoi, strtol and strtoul read into a long, which has 64 bits on Linux, macOS and Android.
   * - **Right:** Windows' 32 bits: 5000000000 is 2147483647, and "-1" without a sign is 4294967295.
   * - **Use:** platform::ReadInt, platform::ReadUnsigned
   * - **Never:** atoi, atol, strtol, strtoul, std::stoi or std::stoul; strtoll, atoll and std::from_chars have one size
   *   everywhere.
   * - **Test:** NumberText.AWholeNumberHas32Bits
   */
  [[nodiscard]] inline bool ReadsPrefixAsWindows(
    const char* const text,
    char** const end,
    const int base
  )
  {
    const char* cursor = text;
    while (*cursor == ' ' || (*cursor >= '\t' && *cursor <= '\r')) {
      ++cursor;
    }
    cursor += *cursor == '+' || *cursor == '-' ? 1 : 0;
    if (cursor[0] != '0') {
      return false;
    }
    const char* read = nullptr;
    if ((base == 0 || base == 2) && (cursor[1] == 'b' || cursor[1] == 'B')) {
      read = cursor + 1; // the 0 alone, where newer libraries read on to the base 2
    } else if ((base == 0 || base == 16) && (cursor[1] == 'x' || cursor[1] == 'X')) {
      const char digit = cursor[2];
      const bool hex =
        (digit >= '0' && digit <= '9') || (digit >= 'a' && digit <= 'f') || (digit >= 'A' && digit <= 'F');
      read = hex ? nullptr : text; // nothing, where others read the 0
    }
    if (read != nullptr && end != nullptr) {
      *end = const_cast<char*>(read);
    }
    return read != nullptr;
  }

  /**
   * strtol(text, end, base) with a long of 32 bits. errno is ERANGE for a number outside them, or stays.
   */
  inline std::int32_t ReadInt(
    const char* const text,
    char** const end = nullptr,
    const int base = 10
  )
  {
    if (ReadsPrefixAsWindows(text, end, base)) {
      return 0;
    }
    const int before = errno; // macOS sets it for a text without a digit, too
    const long long value = std::strtoll(text, end, base);
    const long long read =
      std::clamp<long long>(value, std::numeric_limits<std::int32_t>::min(), std::numeric_limits<std::int32_t>::max());
    errno = read != value ? ERANGE : before;
    return static_cast<std::int32_t>(read);
  }

  /**
   * strtoul(text, end, base) with a long of 32 bits. errno is ERANGE for a number outside them, or stays.
   */
  inline std::uint32_t ReadUnsigned(
    const char* const text,
    char** const end = nullptr,
    const int base = 10
  )
  {
    if (ReadsPrefixAsWindows(text, end, base)) {
      return 0u;
    }
    const char* sign = text;
    while (*sign == ' ' || (*sign >= '\t' && *sign <= '\r')) {
      ++sign;
    }
    const int before = errno;
    errno = 0;
    const unsigned long long value = std::strtoull(text, end, base);
    const unsigned long long size = *sign == '-' ? 0ull - value : value;
    if (errno == ERANGE || size > std::numeric_limits<std::uint32_t>::max()) {
      errno = ERANGE;
      return std::numeric_limits<std::uint32_t>::max();
    }
    errno = before;
    return static_cast<std::uint32_t>(value);
  }
} // namespace platform
