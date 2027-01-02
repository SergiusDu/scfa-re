// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// tools/testwatch/TestEnd.cpp fails a test program that ends before its last test, or that skips one without a row in
// the list. This program plays both parts: with --planted it has two tests of its own, of which the first ends it in
// the way that is asked for.

#include "platform/PlatformDefines.h"
#include "testwatch/Skips.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

#include <gtest/gtest.h>

#if SCFA_PLATFORM_WINDOWS
#define popen _popen
#define pclose _pclose
#else
#include <sys/wait.h>
#endif

namespace
{
  std::string gSelf;
  std::string gLauncher;

  struct Ended
  {
    int status = -1;
    std::string text;
  };

  /**
   * Starts this program through scfa_test_end; `how` is what its first planted test does.
   */
  Ended Planted(
    const std::string& how,
    const std::string& program = gSelf
  )
  {
    const std::string words = "\"" + gLauncher + "\" \"" + program + "\" --planted " + how + " 2>&1";
#if SCFA_PLATFORM_WINDOWS
    std::FILE* const pipe = popen(("\"" + words + "\"").c_str(), "r");
#else
    std::FILE* const pipe = popen(words.c_str(), "r");
#endif
    Ended ended;
    if (pipe == nullptr) {
      return ended;
    }
    char part[4096];
    while (std::fgets(part, sizeof(part), pipe) != nullptr) {
      ended.text += part;
    }
    ended.status = pclose(pipe);
#if !SCFA_PLATFORM_WINDOWS
    ended.status = WIFEXITED(ended.status) ? WEXITSTATUS(ended.status) : 128 + WTERMSIG(ended.status);
#endif
    return ended;
  }

  constexpr const char* kSaid = "before its last test";

  TEST(
    TestEnd,
    AProgramThatEndsEarlyWithoutAFaultFails
  )
  {
    for (const char* const how : {"exit", "_Exit", "before"}) {
      const Ended ended = Planted(how);
      EXPECT_EQ(ended.status, 1) << how << '\n' << ended.text;
      EXPECT_TRUE(ended.text.contains(kSaid)) << how << '\n' << ended.text;
    }
  }

  TEST(
    TestEnd,
    TheResultOfAProgramThatReachesItsEndStays
  )
  {
    const Ended passes = Planted("nothing");
    EXPECT_EQ(passes.status, 0) << passes.text;
    EXPECT_TRUE(passes.text.contains("[  PASSED  ] 2 tests")) << passes.text;
    const Ended fails = Planted("fail");
    EXPECT_EQ(fails.status, 1) << fails.text;
    EXPECT_FALSE(fails.text.contains(kSaid)) << fails.text;
  }

  TEST(
    TestEnd,
    AFaultKeepsItsOwnStatus
  )
  {
    const Ended status = Planted("77");
    EXPECT_EQ(status.status, 77) << status.text;
    EXPECT_FALSE(status.text.contains(kSaid)) << status.text;
    const Ended aborted = Planted("abort");
    EXPECT_NE(aborted.status, 0) << aborted.text;
    EXPECT_FALSE(aborted.text.contains(kSaid)) << aborted.text;
  }

  TEST(
    TestEnd,
    AProgramThatIsNotThereIsNamed
  )
  {
    const Ended ended = Planted("nothing", gSelf + "-is-not-there");
    EXPECT_EQ(ended.status, 127) << ended.text;
    EXPECT_TRUE(ended.text.contains("does not start")) << ended.text;
  }

  TEST(
    TestEnd,
    TheWordsForTheProgramComeAsTheyAre
  )
  {
    const Ended ended = Planted("nothing \"two words\" \"\"");
    EXPECT_TRUE(ended.text.contains("<two words>\n<>\n")) << ended.text;
  }

  void Set(
    const char* const name,
    const std::string& value
  )
  {
#if SCFA_PLATFORM_WINDOWS
    _putenv_s(name, value.c_str()); // an empty value removes it
#else
    value.empty() ? unsetenv(name) : setenv(name, value.c_str(), 1);
#endif
  }

  /**
   * The same with these rows as the list, on a computer of GitHub or another one.
   */
  Ended PlantedWithRows(
    const std::string& how,
    const std::string& rows,
    const bool github = false
  )
  {
    const std::filesystem::path list = std::filesystem::temp_directory_path() / "scfa-test-end-may-skip.tsv";
    std::ofstream(list, std::ios::binary) << "# the rows of this test\n" << rows;
    const char* const here = std::getenv("GITHUB_ACTIONS");
    const std::string before = here == nullptr ? "" : here;
    Set("SCFA_MAY_SKIP", list.string());
    Set("GITHUB_ACTIONS", github ? "true" : "");
    Ended ended = Planted(how);
    Set("SCFA_MAY_SKIP", "");
    Set("GITHUB_ACTIONS", before);
    std::filesystem::remove(list);
    return ended;
  }

  constexpr const char* kWhy = "\tthe planted test has nothing to do\n";

  TEST(
    TestEnd,
    ASkippedTestWithoutARowFails
  )
  {
    for (const std::string& rows : {std::string(), std::string("Planted.TheLastOne\tall\tsometimes") + kWhy}) {
      const Ended ended = PlantedWithRows("skip", rows);
      EXPECT_EQ(ended.status, 1) << ended.text;
      EXPECT_TRUE(ended.text.contains("Planted.TheFirstOne was skipped and no row")) << ended.text;
      EXPECT_TRUE(ended.text.contains("nothing & <nobody>")) << ended.text; // what the test said
    }
  }

  TEST(
    TestEnd,
    ASkippedTestWithItsRowPasses
  )
  {
    for (const char* const when : {"always", "github", "elsewhere", "sometimes"}) {
      const Ended ended = PlantedWithRows("skip", std::string("Planted.TheFirst*\tall\t") + when + kWhy);
      EXPECT_EQ(ended.status, 0) << when << '\n' << ended.text;
      EXPECT_FALSE(ended.text.contains("every test was skipped")) << ended.text;
    }
    const Ended all = PlantedWithRows("skip-all", std::string("Planted.*\tall\talways") + kWhy);
    EXPECT_EQ(all.status, 0) << all.text;
    EXPECT_TRUE(all.text.contains("every test was skipped")) << all.text;
  }

  TEST(
    TestEnd,
    ARowThatDoesNotHoldFails
  )
  {
    const auto rows = [](const std::string& when) {
      return "Planted.TheFirstOne\tall\t" + when + kWhy;
    };
    for (const bool github : {false, true}) {
      const Ended ran = PlantedWithRows("nothing", rows("always"), github);
      EXPECT_EQ(ran.status, 1) << ran.text;
      EXPECT_TRUE(ran.text.contains("Planted.TheFirstOne ran, so its row is out of date")) << ran.text;
      EXPECT_EQ(PlantedWithRows("nothing", rows("github"), github).status, github ? 1 : 0);
      EXPECT_EQ(PlantedWithRows("skip", rows("elsewhere"), github).status, github ? 1 : 0);
      EXPECT_EQ(PlantedWithRows("nothing", rows("sometimes"), github).status, 0);
    }
    EXPECT_TRUE(PlantedWithRows("skip", rows("elsewhere"), true).text.contains("where it has to run"));
    const Ended broken = PlantedWithRows("nothing", rows("never"));
    EXPECT_EQ(broken.status, 1) << broken.text;
    EXPECT_TRUE(broken.text.contains("tests/may-skip.tsv:2: \"never\" is none of")) << broken.text;
  }

  TEST(
    TestEnd,
    AFaultIsNamedBeforeASkip
  )
  {
    const Ended ended = PlantedWithRows("skip-and-fail", "");
    EXPECT_EQ(ended.status, 1) << ended.text;
    EXPECT_FALSE(ended.text.contains("no row")) << ended.text;
  }

  TEST(
    Skips,
    AStarStandsForAnyLetters
  )
  {
    using scfa::testwatch::SkipRowNames;
    EXPECT_TRUE(SkipRowNames("A.B", "A.B"));
    EXPECT_TRUE(SkipRowNames("A.B*", "A.B"));
    EXPECT_TRUE(SkipRowNames("*/A.*/Direct3D1*", "Renderers/A.B/C/Direct3D12"));
    EXPECT_TRUE(SkipRowNames("A.*b*b", "A.abab"));
    EXPECT_FALSE(SkipRowNames("A.B", "A.Bc"));
    EXPECT_FALSE(SkipRowNames("A.B", "xA.B"));
    EXPECT_FALSE(SkipRowNames("A.*/Vulkan", "A.B/Direct3D12"));
  }

  TEST(
    Skips,
    EachWrongRowIsNamed
  )
  {
    std::string wrong;
    const std::string good = std::string("A.B\twindows-x86\tgithub") + kWhy;
    EXPECT_EQ(scfa::testwatch::ReadSkipRows(good + "\r\n# a word\r\n\n" + good, wrong).size(), 2U);
    EXPECT_EQ(wrong, "");
    const std::string bad = "A.B all always because\n" + (std::string("AB\tall\talways") + kWhy) +
      "A.B\tsolaris\talways" + kWhy + "A.B\twindows-mips\talways" + kWhy + "A.B\tall\tnever" + kWhy +
      "A.B\tall\talways\tno\n";
    EXPECT_TRUE(scfa::testwatch::ReadSkipRows(bad, wrong).empty());
    for (int line = 1; line <= 6; ++line) {
      EXPECT_TRUE(wrong.contains("tests/may-skip.tsv:" + std::to_string(line) + ": ")) << line << '\n' << wrong;
    }
  }

  TEST(
    Skips,
    ResultsThatAreCutOffAreNoResults
  )
  {
    const std::string begin =
      "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<testsuites tests=\"3\">\n  <testsuite name=\"A\">\n";
    const std::string tests =
      "<testcase name=\"B/0\" file=\"x\" status=\"run\" result=\"skipped\" classname=\"I/A\">\n"
      "<skipped message=\"f:1&#x0A;no &quot;card&quot;\"><![CDATA[f:1\n</testsuites> <testcase "
      "status=\"run\"]]></skipped>\n"
      "</testcase>\n<testcase name=\"C\" status=\"run\" result=\"completed\" classname=\"A\" />\n"
      "<testcase name=\"D\" status=\"notrun\" result=\"suppressed\" classname=\"A\" />\n";
    EXPECT_FALSE(scfa::testwatch::ReadTestCases(""));
    EXPECT_FALSE(scfa::testwatch::ReadTestCases(begin + tests));
    const auto cases = scfa::testwatch::ReadTestCases(begin + tests + "</testsuite>\n</testsuites>\n");
    ASSERT_TRUE(cases);
    ASSERT_EQ(cases->size(), 2U);
    EXPECT_EQ(cases->front().name, "I/A.B/0");
    EXPECT_TRUE(cases->front().skipped);
    EXPECT_EQ(cases->front().said, "f:1 no \"card\"");
    EXPECT_EQ(cases->back().name, "A.C");
    EXPECT_FALSE(cases->back().skipped);
  }

  class PlantedTest : public testing::Test
  {
  public:
    explicit PlantedTest(
      std::string how
    )
      : mHow(std::move(how))
    {}

    void TestBody() override
    {
      std::fflush(stdout);
      if (mHow == "exit") {
        std::exit(0);
      }
      if (mHow == "_Exit") {
        std::_Exit(0);
      }
      if (mHow == "77") {
        std::_Exit(77);
      }
      if (mHow == "abort") {
        std::abort();
      }
      if (mHow.starts_with("skip")) {
        GTEST_SKIP() << "nothing & <nobody>";
      }
      EXPECT_NE(mHow, "fail");
    }

  private:
    std::string mHow;
  };
} // namespace

int main(
  int count,
  char** arguments
)
{
  gSelf = arguments[0];
  const bool planted = count > 2 && std::string(arguments[1]) == "--planted";
  if (planted) {
    const std::string how = arguments[2];
    for (int word = 3; word < count; ++word) {
      std::printf("<%s>\n", arguments[word]);
    }
    std::fflush(stdout);
    if (how == "before") {
      return 0;
    }
    const std::string last = how == "skip-all" ? how : how == "skip-and-fail" ? "fail" : "";
    for (const bool first : {true, false}) {
      const std::string what = first ? how : last;
      testing::RegisterTest(
        "Planted",
        first ? "TheFirstOne" : "TheLastOne",
        nullptr,
        nullptr,
        __FILE__,
        __LINE__,
        [what]() -> PlantedTest* {
        return new PlantedTest(what);
      }
      );
    }
  } else if (count > 1) {
    gLauncher = arguments[1];
  } else {
    std::fputs("The test requires the path of its completion launcher.\n", stderr);
    return 2;
  }
  testing::InitGoogleTest(&count, arguments);
  if (planted) {
    GTEST_FLAG_SET(filter, "Planted.*");
  }
  return RUN_ALL_TESTS();
}
