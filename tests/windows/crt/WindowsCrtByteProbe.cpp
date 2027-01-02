// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Compares each selected LLVM libc entrypoint with the loaded Windows UCRT.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#windows-c-runtime-ownership

#include <windows.h>

#include <array>
#include <bit>
#include <clocale>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <optional>
#include <type_traits>

namespace
{

  constexpr std::array<std::size_t, 5> offsets{0, 1, 7, 15, 31};
  constexpr std::array<std::size_t, 24> lengths{
    0, 1, 2, 3, 7, 8, 15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128, 129, 255, 256, 257, 1023, 1024, 2048,
  };
  using Buffer = std::array<unsigned char, 2080>;
  using Text = std::array<char, Buffer{}.size()>;
  using Copy = void* (*)(void*, const void*, std::size_t);
  using Fill = void* (*)(void*, int, std::size_t);
  using Find = const void* (*)(const void*, int, std::size_t);
  using Length = std::size_t (*)(const char*);
  using BoundedLength = std::size_t (*)(const char*, std::size_t);
  using FindByte = const char* (*)(const char*, int);
  using SearchCString = const char* (*)(const char*, const char*);
  using Span = std::size_t (*)(const char*, const char*);
  using CopyText = char* (*)(char*, const char*);
  using BoundedCopyText = char* (*)(char*, const char*, std::size_t);

  struct ByteInput
  {
    std::size_t length{};
    std::size_t from{};
    std::size_t to{};
    std::size_t bound{};
    int byte{};
  };

  using ByteDifference = std::optional<ByteInput>;

  template <class Function>
  Function UcrtFunction(
    HMODULE ucrt,
    const char* name
  )
  {
    return std::bit_cast<Function>(GetProcAddress(ucrt, name));
  }

  template <class Function, class... Args>
  bool PrintRetainedComparison(
    HMODULE ucrt,
    const char* name,
    const char* input,
    int llvmResult,
    Args... args
  )
  {
    const auto function = UcrtFunction<Function>(ucrt, name);
    if (function == nullptr) {
      std::printf("%s %s UCRT export absent\n", name, input);
      return false;
    }
    const int ucrtResult = function(args...);
    std::printf("%s %s LLVM=%d UCRT=%d\n", name, input, llvmResult, ucrtResult);
    return true;
  }

  template <class Integer>
  bool PrintBinaryPrefixComparison(
    HMODULE ucrt,
    const char* name,
    int* (*ucrtErrno)()
  )
  {
    const auto parse = UcrtFunction<Integer (*)(const char*, char**, int)>(ucrt, name);
    if (parse == nullptr) {
      std::printf("%s UCRT export absent\n", name);
      return false;
    }
    constexpr char input[] = "0b1";
    char* end = nullptr;
    int* const error = ucrtErrno();
    *error = 0;
    const auto result = parse(input, &end, 0);
    std::printf(
      "%s \"0b1\" base=0 LLVM=(1,3,0) UCRT=(%llu,%td,%d) [value,end,errno]\n",
      name,
      static_cast<unsigned long long>(result),
      end - input,
      *error
    );
    return true;
  }

  bool ReportRetainedComparisons(
    HMODULE ucrt
  )
  {
    // The LLVM values come from its pinned byte, ASCII and integer implementations.
    using CompareBytes = int (*)(const void*, const void*, std::size_t);
    using CompareText = int (*)(const char*, const char*);
    using CompareTextBounded = int (*)(const char*, const char*, std::size_t);
    bool available = PrintRetainedComparison<CompareBytes>(ucrt, "memcmp", "ff:00 n=1", 255, "\xff", "\x00", 1u);
    available &= PrintRetainedComparison<CompareText>(ucrt, "strcmp", "ff:01", 254, "\xff", "\x01");
    available &=
      PrintRetainedComparison<CompareTextBounded>(ucrt, "strncmp", "ff7a:017a n=1", 254, "\xffz", "\x01z", 1u);

    if (const auto ucrtErrno = UcrtFunction<int* (*)()>(ucrt, "_errno")) {
      available &= PrintBinaryPrefixComparison<long>(ucrt, "strtol", ucrtErrno);
      available &= PrintBinaryPrefixComparison<unsigned long>(ucrt, "strtoul", ucrtErrno);
      available &= PrintBinaryPrefixComparison<long long>(ucrt, "strtoll", ucrtErrno);
      available &= PrintBinaryPrefixComparison<unsigned long long>(ucrt, "strtoull", ucrtErrno);
    } else {
      std::fputs("Integer comparison requires the UCRT _errno export.\n", stderr);
      available = false;
    }

    const auto locale = UcrtFunction<char* (*)(int, const char*)>(ucrt, "setlocale");
    if (locale == nullptr) {
      std::fputs("Character comparison requires the UCRT setlocale export.\n", stderr);
      return false;
    }
    struct CharacterCase
    {
      const char* name;
      unsigned int ascii;
      int llvmAscii;
      unsigned int cp1252;
      int llvmCp1252;
    };
    constexpr CharacterCase characters[] = {
      {"isalnum", '0', 1, 0xe9, 0},
      {"isalpha", 'A', 1, 0xe9, 0},
      {"isblank", '\t', 1, 0xa0, 0},
      {"iscntrl", 0x1f, 1, 0x85, 0},
      {"isdigit", '0', 1, 0xe9, 0},
      {"isgraph", '!', 1, 0xe9, 0},
      {"islower", 'a', 1, 0xe9, 0},
      {"isprint", ' ', 1, 0xe9, 0},
      {"ispunct", '!', 1, 0xa1, 0},
      {"isspace", ' ', 1, 0xa0, 0},
      {"isupper", 'A', 1, 0xc9, 0},
      {"isxdigit", 'A', 1, 0xe9, 0},
      {"tolower", 'A', 'a', 0xc9, 0xc9},
      {"toupper", 'a', 'A', 0xe9, 0xe9},
    };
    for (const char* requested : {"C", ".1252"}) {
      const char* selected = locale(LC_CTYPE, requested);
      if (selected == nullptr) {
        std::printf("UCRT locale unavailable: %s\n", requested);
        available = false;
        continue;
      }
      const bool ascii = requested[0] == 'C';
      for (const auto& input : characters) {
        const auto function = UcrtFunction<int (*)(int)>(ucrt, input.name);
        if (function == nullptr) {
          std::printf("%s UCRT export absent\n", input.name);
          available = false;
          continue;
        }
        const unsigned int byte = ascii ? input.ascii : input.cp1252;
        std::printf(
          "%s LC_CTYPE=%s byte=%02x LLVM=%d UCRT=%d\n",
          input.name,
          selected,
          byte,
          ascii ? input.llvmAscii : input.llvmCp1252,
          function(static_cast<int>(byte))
        );
      }
    }
    return locale(LC_CTYPE, "C") != nullptr && available;
  }

  ByteDifference CopyDifference(
    Copy linked,
    Copy ucrt,
    const Buffer& content,
    bool overlap
  )
  {
    for (const auto count : lengths) {
      for (const auto from : offsets) {
        for (const auto to : offsets) {
          Buffer actual = content;
          Buffer expected = content;
          const auto* linkedSource = overlap ? actual.data() : content.data();
          const auto* ucrtSource = overlap ? expected.data() : content.data();
          const auto actualResult = linked(actual.data() + to, linkedSource + from, count);
          const auto expectedResult = ucrt(expected.data() + to, ucrtSource + from, count);
          if (actualResult != actual.data() + to || expectedResult != expected.data() + to || actual != expected) {
            return ByteInput{.length = count, .from = from, .to = to};
          }
        }
      }
    }
    return std::nullopt;
  }

  ByteDifference FillDifference(
    Fill linked,
    Fill ucrt,
    const Buffer& content
  )
  {
    for (const auto count : lengths) {
      for (const auto offset : offsets) {
        for (const int byte : {-257, -1, 0, 1, 127, 128, 255, 256, 511}) {
          Buffer actual = content;
          Buffer expected = content;
          const auto actualResult = linked(actual.data() + offset, byte, count);
          const auto expectedResult = ucrt(expected.data() + offset, byte, count);
          if (
            actualResult != actual.data() + offset || expectedResult != expected.data() + offset || actual != expected
          ) {
            return ByteInput{.length = count, .to = offset, .byte = byte};
          }
        }
      }
    }
    return std::nullopt;
  }

  ByteDifference FindDifference(
    Find linked,
    Find ucrt,
    const Buffer& content
  )
  {
    for (const auto count : lengths) {
      for (const auto offset : offsets) {
        const auto* start = content.data() + offset;
        for (int byte = -256; byte <= 255; ++byte) {
          if (linked(start, byte, count) != ucrt(start, byte, count)) {
            return ByteInput{.length = count, .from = offset, .byte = byte};
          }
        }
      }
    }
    return std::nullopt;
  }

  ByteDifference LengthDifference(
    Length linked,
    Length ucrt
  )
  {
    Text content{};
    content.fill('x');
    for (const auto count : lengths) {
      for (const auto offset : offsets) {
        content[offset + count] = '\0';
        const auto* start = content.data() + offset;
        if (linked(start) != count || ucrt(start) != count) {
          return ByteInput{.length = count, .from = offset};
        }
        content[offset + count] = 'x';
      }
    }
    return std::nullopt;
  }

  Text MakeText()
  {
    Text text{};
    for (std::size_t index = 0; index < text.size(); ++index) {
      text[index] = static_cast<char>(1 + (index * 149 + index / 13) % 255);
    }
    return text;
  }

  template <class Compare>
  ByteDifference ForEachText(Compare compare)
  {
    auto text = MakeText();
    for (const auto length : lengths) {
      for (const auto from : offsets) {
        char& terminator = text[from + length];
        const char previous = terminator;
        terminator = '\0';
        if (const auto difference = compare(text.data() + from, ByteInput{.length = length, .from = from})) {
          return difference;
        }
        terminator = previous;
      }
    }
    return std::nullopt;
  }

  ByteDifference FindByteDifference(FindByte linked, FindByte ucrt)
  {
    return ForEachText([=](const char* input, ByteInput test) -> ByteDifference {
      for (int byte = -256; byte <= 511; ++byte) {
        if (linked(input, byte) != ucrt(input, byte)) {
          test.byte = byte;
          return test;
        }
      }
      return std::nullopt;
    });
  }

  template <class Function>
  ByteDifference SearchTextDifference(Function linked, Function ucrt)
  {
    constexpr std::array needles{"", "x", "xxxy", "\xff\x80", "\x01\x02\xff"};
    return ForEachText([=](const char* input, ByteInput test) -> ByteDifference {
      for (std::size_t index = 0; index < needles.size(); ++index) {
        if (linked(input, needles[index]) != ucrt(input, needles[index])) {
          test.byte = static_cast<int>(index);
          return test;
        }
      }
      for (const auto offset : offsets) {
        const auto start = offset <= test.length ? offset : test.length;
        if (linked(input, input + start) != ucrt(input, input + start)) {
          test.byte = -1;
          test.to = start;
          return test;
        }
      }
      return std::nullopt;
    });
  }

  ByteDifference BoundedLengthDifference(BoundedLength linked, BoundedLength ucrt)
  {
    return ForEachText([=](const char* input, ByteInput test) -> ByteDifference {
      for (const auto bound : lengths) {
        if (linked(input, bound) != ucrt(input, bound)) {
          test.bound = bound;
          return test;
        }
      }
      return std::nullopt;
    });
  }

  template <class Function>
  ByteDifference CopyTextDifference(Function linked, Function ucrt, bool append)
  {
    constexpr std::size_t capacity = 2084;
    return ForEachText([=](const char* input, ByteInput test) -> ByteDifference {
      for (const auto to : offsets) {
        const auto compare = [&](std::size_t bound) {
          std::array<char, capacity> actual;
          actual.fill('!');
          if (append) {
            actual[to + 3] = '\0';
          }
          auto expected = actual;
          auto* actualStart = actual.data() + to;
          auto* expectedStart = expected.data() + to;
          const auto call = [&](Function function, char* destination) {
            if constexpr (std::is_same_v<Function, BoundedCopyText>) {
              return function(destination, input, bound);
            } else {
              return function(destination, input);
            }
          };
          return call(linked, actualStart) == actualStart && call(ucrt, expectedStart) == expectedStart &&
              actual == expected;
        };
        if constexpr (std::is_same_v<Function, BoundedCopyText>) {
          for (const auto bound : lengths) {
            if (!compare(bound)) {
              test.to = to;
              test.bound = bound;
              return test;
            }
          }
        } else if (!compare(0)) {
          test.to = to;
          return test;
        }
      }
      return std::nullopt;
    });
  }

  template <class Function, class Compare, class... Input>
  bool Report(
    HMODULE library,
    const char* name,
    Function linked,
    Compare compare,
    const Input&... input
  )
  {
    const auto reference = UcrtFunction<Function>(library, name);
    if (reference == nullptr) {
      std::printf("%s %s differs: UCRT export absent\n", name, SCFA_CRT_PROBE_FORM);
      return false;
    }
    const Function volatile entry = linked;
    if (const auto difference = compare(entry, reference, input...)) {
      const auto& [length, from, to, bound, byte] = *difference;
      std::printf(
        "%s %s differs: length=%zu from=%zu to=%zu bound=%zu byte=%d\n",
        name,
        SCFA_CRT_PROBE_FORM,
        length,
        from,
        to,
        bound,
        byte
      );
      return false;
    }
    std::printf("%s %s equal\n", name, SCFA_CRT_PROBE_FORM);
    return true;
  }

} // namespace

int main()
{
  const auto ucrt = LoadLibraryExW(L"ucrtbase.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
  if (ucrt == nullptr) {
    std::fputs("Could not load the system UCRT.\n", stderr);
    return 1;
  }
  Buffer content{};
  for (std::size_t index = 0; index < content.size(); ++index) {
    content[index] = static_cast<unsigned char>(index * 149 + index / 13);
  }

  bool equal = Report(ucrt, "memcpy", static_cast<Copy>(&std::memcpy), CopyDifference, content, false);
  equal &= Report(ucrt, "memmove", static_cast<Copy>(&std::memmove), CopyDifference, content, true);
  equal &= Report(ucrt, "memset", static_cast<Fill>(&std::memset), FillDifference, content);
  equal &= Report(ucrt, "memchr", static_cast<Find>(&std::memchr), FindDifference, content);
  equal &= Report(ucrt, "strlen", static_cast<Length>(&std::strlen), LengthDifference);
  equal &= Report(ucrt, "strchr", static_cast<FindByte>(&std::strchr), FindByteDifference);
  equal &= Report(ucrt, "strrchr", static_cast<FindByte>(&std::strrchr), FindByteDifference);
  equal &= Report(ucrt, "strstr", static_cast<SearchCString>(&std::strstr), SearchTextDifference<SearchCString>);
  equal &= Report(ucrt, "strpbrk", static_cast<SearchCString>(&std::strpbrk), SearchTextDifference<SearchCString>);
  equal &= Report(ucrt, "strspn", static_cast<Span>(&std::strspn), SearchTextDifference<Span>);
  equal &= Report(ucrt, "strcspn", static_cast<Span>(&std::strcspn), SearchTextDifference<Span>);
  equal &= Report(ucrt, "strnlen", static_cast<BoundedLength>(&::strnlen), BoundedLengthDifference);
  equal &= Report(ucrt, "strcpy", static_cast<CopyText>(&std::strcpy), CopyTextDifference<CopyText>, false);
  equal &= Report(ucrt, "strcat", static_cast<CopyText>(&std::strcat), CopyTextDifference<CopyText>, true);
  equal &= Report(
    ucrt, "strncpy", static_cast<BoundedCopyText>(&std::strncpy), CopyTextDifference<BoundedCopyText>, false
  );
  equal &= Report(ucrt, "strncat", static_cast<BoundedCopyText>(&std::strncat), CopyTextDifference<BoundedCopyText>, true);
  const bool retainedResultsAvailable = ReportRetainedComparisons(ucrt);
  FreeLibrary(ucrt);
  return equal && retainedResultsAvailable ? 0 : 1;
}
