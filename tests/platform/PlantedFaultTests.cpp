// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// `scfa test memory` and `scfa test races` find what their help says. Each fault is made here on purpose, in a process
// of its own, which must end with the report of it. When an option is lost from the build, from a test preset or from a
// newer compiler, the other tests go on passing and only these fail. What is off on a system stands in the rows of the
// options: https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

#include "platform/PlatformDefines.h"
#include "Checkout.h"
#if SCFA_PLATFORM_LINUX && defined(SCFA_HAS_PLANTED_ORDER)
#include <dlfcn.h>
#endif

#define SCFA_PLANTED [[gnu::noinline]]

namespace
{
  /** What a report has to say, each part anywhere in it: GoogleTest has no such matcher without gmock, and no groups on
   * Windows. */
  class Says : public testing::MatcherInterface<const std::string&>
  {
  public:
    explicit Says(
      std::vector<std::string> parts
    )
      : mParts(std::move(parts))
    {}

    bool MatchAndExplain(
      const std::string& report,
      testing::MatchResultListener* const listener
    ) const override
    {
      for (const std::string& part : mParts) {
        if (!std::string_view(report).contains(part)) {
          *listener << "it does not say " << part;
          return false;
        }
      }
      return true;
    }

    void DescribeTo(
      std::ostream* const out
    ) const override
    {
      *out << "says each of:";
      for (const std::string& part : mParts) {
        *out << " " << part;
      }
    }

  private:
    std::vector<std::string> mParts;
  };

  template <class... Part>
  testing::Matcher<const std::string&> Report(
    const Part&... parts
  )
  {
    return testing::MakeMatcher(new Says({parts...}));
  }

  /** Gives back what it gets, so that neither the compiler nor its warnings see the fault that is planted with it. */
  template <class T>
  SCFA_PLANTED T Opaque(
    const T value
  )
  {
    volatile T kept = value;
    return kept;
  }

  class PlantedFaultDeathTest : public testing::Test
  {
  protected:
    void SetUp() override
    {
      GTEST_FLAG_SET(death_test_style, "threadsafe"); // a program started anew, not a copy of this one
    }
  };

#if __has_feature(address_sanitizer)
  // ---- AddressSanitizer ----

  SCFA_PLANTED int ReadsPastTheEnd(
    const int* const numbers
  )
  {
    return numbers[Opaque(4)];
  }

  SCFA_PLANTED int CallsTheReader()
  {
    const std::unique_ptr<int[]> numbers = std::make_unique<int[]>(4);
    return Opaque(ReadsPastTheEnd(Opaque(numbers.get()))) + 1; // the 1 keeps the call from being the last thing here
  }

  SCFA_PLANTED int ReadsAfterTheDelete()
  {
    int* const number = Opaque(new int(1));
    delete number;
    return *Opaque(number);
  }

  SCFA_PLANTED void CopiesOverlappingRanges(
    char* const buffer,
    const std::size_t count
  )
  {
    std::memcpy(buffer + 1, buffer, count);
  }

  TEST_F(
    PlantedFaultDeathTest,
    OverlappingCopyIsReported
  )
  {
    char bytes[] = "abcde";
    std::memmove(bytes + 1, bytes, 4);
    EXPECT_STREQ(bytes, "aabcd");
    EXPECT_DEATH(CopiesOverlappingRanges(Opaque(bytes), Opaque(std::size_t{4})), "memcpy-param-overlap");
  }

  // Both name the callers too, by function: rows address and names-in-a-report.
  TEST_F(
    PlantedFaultDeathTest,
    AReadOutsideItsMemoryIsNamedWithItsCallers
  )
  {
    EXPECT_DEATH((void)Opaque(CallsTheReader()), Report("heap-buffer-overflow", "ReadsPastTheEnd", "CallsTheReader"));
    EXPECT_DEATH((void)Opaque(ReadsAfterTheDelete()), Report("heap-use-after-free", "ReadsAfterTheDelete"));
  }

  // Row address-strings: atoi stops at the letter, and the text goes on without an end. It is not strtol, which
  // nothing watches on Windows with the C library inside the program.
  TEST_F(
    PlantedFaultDeathTest,
    ATextWithoutAnEndIsNamed
  )
  {
    EXPECT_DEATH(
      {
        const std::unique_ptr<char[]> text = std::make_unique_for_overwrite<char[]>(4);
        std::memcpy(text.get(), "12xy", 4);
        (void)Opaque(std::atoi(Opaque(text.get())));
      },
      Report("heap-buffer-overflow")
    );
  }

  SCFA_PLANTED int ReadsAnEmptyOptional(
    std::optional<int>& number
  )
  {
    number.reset();
    return *number;
  }

  // Rows library-checks and address-traps: the memory is there, but no value in it. The library stops by an
  // instruction, and AddressSanitizer names the place.
  TEST_F(
    PlantedFaultDeathTest,
    AnOptionalWithoutAValueIsNamed
  )
  {
    EXPECT_DEATH(
      {
        std::optional<int> number(Opaque(1));
        (void)Opaque(ReadsAnEmptyOptional(number));
      },
      Report("AddressSanitizer", "ReadsAnEmptyOptional")
    );
  }

#if !SCFA_PLATFORM_WINDOWS
  SCFA_PLANTED int* PointsToALocal()
  {
    int local = Opaque(1);
    return Opaque(&local);
  }

  // Row address-after-return
  TEST_F(
    PlantedFaultDeathTest,
    ALocalOfAFunctionThatHasEndedIsNamed
  )
  {
    EXPECT_DEATH((void)Opaque(*PointsToALocal()), Report("stack-use-after-return"));
  }
#endif

#if SCFA_PLATFORM_LINUX && defined(SCFA_HAS_PLANTED_ORDER)
  // Row address-initializers: the module has two files, and the first one reads what the second one makes.
  TEST_F(
    PlantedFaultDeathTest,
    AGlobalThatIsReadBeforeItIsMadeIsNamed
  )
  {
    EXPECT_DEATH(
      {
        if (dlopen(scfa::tests::PathFromBuild("planted-order").c_str(), RTLD_NOW) == nullptr) {
          std::fputs(dlerror(), stderr);
        }
      },
      Report("initialization-order-fiasco")
    );
  }
#endif

  // ---- What C++ leaves undefined ----

  // On Windows the program is stopped by an instruction and says nothing: its runtime is not there.
#if SCFA_PLATFORM_WINDOWS
#define SCFA_UNDEFINED(text) Report("")
#else
#define SCFA_UNDEFINED(text) Report("runtime error", text)
#endif

  enum Plain
  {
    PlainOne = 1,
    PlainTwo = 2
  };

  int TakesALong(
    const long number
  )
  {
    return static_cast<int>(number);
  }

  // Row undefined-behaviour: one of each kind that the engine can have. A sum that is too large is none here, as
  // -fwrapv says what it is.
  TEST_F(
    PlantedFaultDeathTest,
    WhatCppLeavesUndefinedStops
  )
  {
    EXPECT_DEATH((void)Opaque(static_cast<int>(Opaque(1e30F))), SCFA_UNDEFINED("outside the range"));
    EXPECT_DEATH((void)Opaque(1 << Opaque(32)), SCFA_UNDEFINED("shift exponent"));
    EXPECT_DEATH((void)Opaque(Opaque(1) / Opaque(0)), SCFA_UNDEFINED("division by zero"));
    EXPECT_DEATH(
      {
        const std::uint8_t two = Opaque(std::uint8_t{2});
        bool wrong = false;
        std::memcpy(&wrong, &two, 1);
        (void)Opaque(Opaque(&wrong)[0]);
      },
      SCFA_UNDEFINED("not a valid value for type")
    );
    EXPECT_DEATH(
      {
        const int seven = Opaque(7);
        Plain wrong = PlainOne;
        std::memcpy(&wrong, &seven, sizeof(wrong));
        (void)Opaque(Opaque(&wrong)[0]);
      },
      SCFA_UNDEFINED("not a valid value for type")
    );
    EXPECT_DEATH(
      {
        alignas(8) char bytes[8]{};
        (void)Opaque(*reinterpret_cast<int*>(Opaque(&bytes[1])));
      },
      SCFA_UNDEFINED("misaligned address")
    );
    EXPECT_DEATH(
      {
        int numbers[4]{};
        (void)Opaque(numbers[Opaque(5)]);
      },
      SCFA_UNDEFINED("out of bounds")
    );
    EXPECT_DEATH(
      {
        void* const address = Opaque(reinterpret_cast<void*>(&TakesALong));
        (void)Opaque(reinterpret_cast<int (*)(int)>(address)(1));
      },
      SCFA_UNDEFINED("incorrect function type")
    );
  }
#endif

#if __has_feature(address_sanitizer)
  /** The same fault as below, in a function that cmake/settings/memory-ignored.txt names. */
  SCFA_PLANTED int PlantedAndPassedOver(
    const int number
  )
  {
    return number << Opaque(32);
  }

  SCFA_PLANTED int PlantedAndFound(
    const int number
  )
  {
    return number << Opaque(32);
  }

  // Row address-known. A shift by the whole width does no harm on any processor, so what is passed over goes on.
  TEST_F(
    PlantedFaultDeathTest,
    WhatTheListNamesIsPassedOver
  )
  {
    EXPECT_DEATH((void)Opaque(PlantedAndFound(7)), SCFA_UNDEFINED("shift exponent"));
    EXPECT_EXIT(
      {
        (void)Opaque(PlantedAndPassedOver(7));
        std::exit(EXIT_SUCCESS);
      },
      testing::ExitedWithCode(0),
      ""
    );
  }
#endif

#if __has_feature(thread_sanitizer)
  // ---- ThreadSanitizer ----

  int gShared = 0; // both threads write it, without an order

  [[noreturn, gnu::noinline]] void WritesFromTwoThreads()
  {
    std::thread other([] {
      gShared = Opaque(1);
    });
    gShared = Opaque(2);
    other.join();
    std::exit(
      gShared == 3 ? EXIT_FAILURE : EXIT_SUCCESS
    ); // 1 or 2, and the runtime makes a failure of it after a report
  }

  // Row races, and names-in-a-report
  TEST_F(
    PlantedFaultDeathTest,
    TwoThreadsThatWriteOneNumberAreNamed
  )
  {
    EXPECT_DEATH(WritesFromTwoThreads(), Report("data race", "gShared", "WritesFromTwoThreads"));
  }
#endif
} // namespace
