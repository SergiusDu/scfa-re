// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// A test that is left out on one system, or under a sanitizer, says why: with the issue that brings it back, or with
// what makes it impossible there. Else a fault hides behind a green line, and nobody looks for it again.
// tools/testwatch/TestEnd.cpp compares what was skipped in a run with the list tests/may-skip.tsv.

#include "Rules.h"
#include "testwatch/Skips.h"

#include <ranges>
#include <string_view>
#include <utility>

using namespace rules;

namespace
{
  /**
   * Whether a line is empty or a comment, also one within a block.
   */
  bool SaysNothing(
    std::string_view line
  )
  {
    line.remove_prefix(std::min(line.find_first_not_of(" \t"), line.size()));
    if (line.starts_with("/*")) {
      const std::size_t end = line.find("*/", 2);
      return end == line.npos || line.find_first_not_of(" \t\r", end + 2) == line.npos;
    }
    return line.empty() || line.starts_with("//") || line.starts_with("* ") || line.starts_with("*/") || line == "*";
  }

  /**
   * Each GTEST_SKIP that stands directly behind an `#if` with a system or a sanitizer, without an issue or a reason.
   */
  Breaches SkipsWithoutAReason(
    const Texts& texts
  )
  {
    static const std::regex condition(R"(^\s*#\s*(if|elif)\b.*(SCFA_PLATFORM_|SCFA_ARCH_|_sanitizer))");
    static const std::regex reason(R"(https://github\.com/Draiget/scfa-re/issues/\d+|"cannot work here: [^"]{20,})");
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      bool decided = false; // the last line that is no comment was such an #if
      const auto lines = Lines(text);
      for (std::size_t at = 0; at < lines.size(); ++at) {
        const auto& [number, line] = lines[at];
        if (SaysNothing(line)) {
          continue;
        }
        const bool here = std::exchange(decided, std::regex_search(line, condition));
        if (here && line.contains("GTEST_SKIP()")) {
          std::string words;
          for (std::size_t next = at; next < lines.size(); ++next) {
            words += lines[next].second;
            if (lines[next].second.ends_with(";")) {
              break;
            }
          }
          if (!std::regex_search(words, reason)) {
            breaches.push_back(
              {file,
               number,
               "a test is left out on a system or under a sanitizer without its reason",
               "a fault can hide behind it, and nobody brings the test back",
               "Name the open issue that cures it, or write \"cannot work here: \" and what makes it impossible"}
            );
          }
        }
      }
    }
    return breaches;
  }

  const Texts& Tests()
  {
    static const Texts texts = [] {
      Texts all;
      ReadWhere(all, "tests", [](const std::string& name) {
        return name.ends_with(".cpp") || name.ends_with(".h") || name.ends_with(".inl");
      });
      std::erase_if(all, [](const auto& one) {
        return one.first.starts_with("tests/launch/"); // whose texts are examples
      });
      return all;
    }();
    return texts;
  }

  TEST(
    SkipRules,
    ATestThatIsLeftOutSaysWhy
  )
  {
    const Breaches breaches = SkipsWithoutAReason(Tests());
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
  }

  TEST(
    SkipRules,
    ATestThatIsLeftOutSaysWhy_FindsEachMistake
  )
  {
    const std::string file = "tests/core/HeapTests.cpp";
    const auto with = [&](const std::string& text) {
      Texts texts = Tests();
      texts[file] += text;
      return texts;
    };
    const std::string what = "without its reason";
    const std::string mac = "#if SCFA_PLATFORM_MACOS\n";
    ExpectFound(SkipsWithoutAReason, with(mac + "  GTEST_SKIP();\n#endif\n"), file, what);
    ExpectFound(SkipsWithoutAReason, with(mac + "  GTEST_SKIP() << \"red here\";\n#endif\n"), file, what);
    ExpectFound(SkipsWithoutAReason, with(mac + "  GTEST_SKIP() << \"cannot work here: no\";\n#endif\n"), file, what);
    ExpectFound(
      SkipsWithoutAReason, with("#if __has_feature(thread_sanitizer)\n  GTEST_SKIP()\n    << 1;\n#endif\n"), file, what
    );
    for (const std::string between : {"  // why\n", "  /* why */\n", "  /**\n   * Why.\n   *\n   */\n", "\n"}) {
      ExpectFound(SkipsWithoutAReason, with(mac + between + "  GTEST_SKIP();\n#endif\n"), file, what);
    }
    ExpectFound(SkipsWithoutAReason, with("#if 0\n#elif SCFA_ARCH_X86\n  GTEST_SKIP();\n#endif\n"), file, what);

    EXPECT_TRUE(SkipsWithoutAReason(with("  GTEST_SKIP() << \"no screen\";\n")).empty());
    EXPECT_TRUE(
      SkipsWithoutAReason(
        with(mac + "  GTEST_SKIP() << \"x: https://github.com/Draiget/scfa-re/issues/822\";\n#endif\n  GTEST_SKIP();\n")
      )
        .empty()
    );
  }

  constexpr auto kMaySkip = "tests/may-skip.tsv";

  /**
   * The rows of the list that nothing can read, that name no test, or that stand there twice.
   */
  Breaches RowsOfNoTest(
    const Texts& texts
  )
  {
    static const std::regex declared(R"(\bTEST(?:_F|_P)?\(\s*(\w+),\s*(\w+)\s*\))");
    std::set<std::pair<std::string, std::string>> tests;
    for (const auto& [file, text] : texts) {
      if (file != kMaySkip) {
        for (std::sregex_iterator one(text.begin(), text.end(), declared), end; one != end; ++one) {
          tests.emplace((*one)[1], (*one)[2]);
        }
      }
    }
    Breaches breaches;
    std::string wrong;
    const auto rows = scfa::testwatch::ReadSkipRows(texts.at(kMaySkip), wrong);
    for (const auto& [number, line] : Lines(wrong)) {
      if (!line.empty()) {
        breaches.push_back(
          {kMaySkip, number, line, "each test program would fail for it", "Write the row as the head of the file says"}
        );
      }
    }
    std::set<std::pair<std::string, std::string>> seen;
    for (const auto& row : rows) {
      const auto parts = [](const std::string_view name) {
        std::vector<std::string> found;
        for (const auto part : std::views::split(name, '/')) {
          found.emplace_back(part.begin(), part.end());
        }
        return found;
      };
      // <where it is instantiated>/<suite>.<case>/<parameter>
      const std::size_t point = row.test.find('.');
      const auto suites = parts(std::string_view(row.test).substr(0, point));
      const std::string name = parts(std::string_view(row.test).substr(point + 1)).front();
      const bool found = std::ranges::any_of(tests, [&](const auto& test) {
        return scfa::testwatch::SkipRowNames(name, test.second) && std::ranges::any_of(suites, [&](const auto& suite) {
          return suite.find_first_not_of('*') != suite.npos && scfa::testwatch::SkipRowNames(suite, test.first);
        });
      });
      if (!found) {
        breaches.push_back(
          {kMaySkip,
           row.line,
           row.test + " is no test",
           "the row allows nothing, and the test that it was for may have got another name",
           "Write the test's name of today, or delete the row"}
        );
      }
      if (!seen.emplace(row.test, row.system).second) {
        breaches.push_back(
          {kMaySkip, row.line, row.test + " has two rows for one system", "they can contradict each other", "Keep one"}
        );
      }
    }
    return breaches;
  }

  Texts TestsAndTheirSkips()
  {
    Texts texts = Tests();
    ReadWhere(texts, "tests", [](const std::string& name) {
      return name == "tests/may-skip.tsv" || (name.starts_with("tests/launch/") && name.ends_with(".cpp"));
    });
    return texts;
  }

  TEST(
    SkipRules,
    EachRowOfTheListNamesATest
  )
  {
    const Texts texts = TestsAndTheirSkips();
    ASSERT_TRUE(texts.contains(kMaySkip));
    const Breaches breaches = RowsOfNoTest(texts);
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
  }

  TEST(
    SkipRules,
    EachRowOfTheListNamesATest_FindsEachMistake
  )
  {
    Texts texts{{"tests/a/ATests.cpp", "TEST(\n  Heap,\n  Stays\n)\nTEST_P(Pass, IsDrawn)\n"}};
    const auto with = [&texts](const std::string& row) -> const Texts& {
      texts[kMaySkip] = row + "\tall\tsometimes\tthis computer has one processor\n";
      return texts;
    };
    EXPECT_TRUE(RowsOfNoTest(with("Heap.Stays")).empty());
    EXPECT_TRUE(RowsOfNoTest(with("Renderers/Pass.Is*/Vulkan")).empty());
    for (const char* const gone : {"Heap.Stay", "Heaps.Stays", "Pass.Stays", "*.Stays", "Renderers/*.IsDrawn/Vulkan"}) {
      ExpectFound(RowsOfNoTest, with(gone), kMaySkip, "is no test");
    }
    ExpectFound(RowsOfNoTest, with("Heap"), kMaySkip, "is no <Suite>.<Case>");
    texts[kMaySkip] = with("Heap.Stays").at(kMaySkip) + texts[kMaySkip];
    ExpectFound(RowsOfNoTest, texts, kMaySkip, "two rows");
  }

  constexpr auto kRaces = "cmake/launch/commands/test/races.cmake";

  /**
   * The tests that `scfa test races` leaves out by name, without a word on them in the comment above the list.
   */
  Breaches LeftOutOfTheRacesUnsaid(
    const Texts& texts
  )
  {
    constexpr std::string_view kList = "set(SCFA_TESTS_OF_ONE_THREAD ";
    std::string comment;
    std::string list;
    for (const auto& [number, line] : Lines(texts.at(kRaces))) {
      if (line.starts_with(kList) || !list.empty()) {
        list += (list.empty() ? line.substr(kList.size()) : line) + ' '; // it may go on in the next line
        if (const std::size_t end = list.find(')'); end != std::string::npos) {
          list.resize(end);
          break;
        }
        continue;
      }
      comment = line.starts_with("#") ? comment + line + '\n' : "";
    }
    if (list.empty()) {
      return {{kRaces, 1, "SCFA_TESTS_OF_ONE_THREAD is gone", "this rule reads nothing", "Name the new list here"}};
    }
    Breaches breaches;
    std::istringstream names(list);
    for (std::string name; names >> name;) {
      if (!comment.contains("- `" + name + "`: ")) {
        breaches.push_back(
          {kRaces,
           1,
           "the race tests leave out " + name + " without its reason",
           "a race in it stays unseen, and nobody knows that it was passed over",
           "Write \"# - `" + name + "`: \" and why it has nothing to find above the list, or take it out of the list"}
        );
      }
    }
    return breaches;
  }

  TEST(
    SkipRules,
    TheRaceTestsSayWhatTheyLeaveOut
  )
  {
    Texts texts = Checkout();
    const Breaches breaches = LeftOutOfTheRacesUnsaid(texts);
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
    std::string& races = texts[kRaces];
    races = std::regex_replace(races, std::regex(R"(\(SCFA_TESTS_OF_ONE_THREAD )"), "(SCFA_TESTS_OF_ONE_THREAD jobs ");
    ExpectFound(LeftOutOfTheRacesUnsaid, texts, kRaces, "the race tests leave out jobs without its reason");
    races = std::regex_replace(
      races, std::regex(R"(\(SCFA_TESTS_OF_ONE_THREAD jobs )"), "(SCFA_TESTS_OF_ONE_THREAD math_dump\n  core "
    );
    ExpectFound(LeftOutOfTheRacesUnsaid, texts, kRaces, "the race tests leave out core without its reason");
  }

  /**
   * Starts of a test program by a workflow where nobody looks at what it skips. ctest starts each through that program
   * itself, and the words of `cmake/launch/checks` are those of the workflows (cmake/launch/check-files.cmake).
   */
  Breaches StartsWithoutAJudge(
    const Texts& texts
  )
  {
    static const std::regex start(R"rx(^\s*(?:- )?(?:run: )?(?:& )?"?(?:\S*/)?(scfa_\w+_tests)(?:\.exe)?"?(?: |$))rx");
    static const std::regex list(R"rx(^( *)(?:- )?path: \|)rx"); // files to keep, which nothing starts
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (!file.starts_with(".github/workflows/")) {
        continue;
      }
      if (file == ".github/workflows/x87-reference.yml") {
        // android-sim.yml starts scfa_x87_soft_tests with the list. The other one is skipped only without its variable.
        if (!text.contains("SCFA_X87_CHECKED_BUILD=\"$ARM64\" \"$X64/scfa_x87_workflow_tests\"")) {
          breaches.push_back(
            {file,
             1,
             "starts scfa_x87_workflow_tests without SCFA_X87_CHECKED_BUILD",
             "its check of the workflow's own paths would be skipped on every computer",
             "Set it to the folder of the build for ARM64, in the same line"}
          );
        }
        continue;
      }
      std::size_t listed = std::string::npos; // how far in the list stands that this line may belong to
      for (const auto& [number, line] : Lines(text)) {
        const std::size_t in = line.find_first_not_of(' ');
        if (listed != std::string::npos && in > listed) {
          continue;
        }
        std::smatch found;
        listed = std::regex_search(line, found, list) ? static_cast<std::size_t>(found[1].length()) : std::string::npos;
        if (std::regex_search(line, found, start)) {
          breaches
            .push_back(
              {file,
               number,
               "starts " + found[1].str() + " by itself",
               "a test that it skips looks like one that passed",
               "Start it with ctest, or through testwatch/scfa_test_end of its build folder "
               "(tools/testwatch/TestEnd.cpp)"}
            );
        }
      }
    }
    return breaches;
  }

  TEST(
    SkipRules,
    NoWorkflowStartsATestProgramAlone
  )
  {
    ExpectKept(StartsWithoutAJudge);
  }

  TEST(
    SkipRules,
    NoWorkflowStartsATestProgramAlone_FindsEach
  )
  {
    for (const auto& [file, judge] : {
           std::pair{".github/workflows/android-sim.yml", "build/android-x64-release/testwatch/scfa_test_end "},
           std::pair{".github/workflows/android-sim.yml", "bin/testwatch/scfa_test_end "},
           std::pair{
             ".github/workflows/release-checks.yml", "\"build/clang-x64-release/testwatch/scfa_test_end.exe\" "
           },
         }) {
      ExpectFound(StartsWithoutAJudge, Planted(Checkout(), file, judge, ""), file, "by itself");
    }
    const std::string reference = ".github/workflows/x87-reference.yml";
    ExpectFound(
      StartsWithoutAJudge,
      Planted(Checkout(), reference, "SCFA_X87_CHECKED_BUILD=\"$ARM64\" ", ""),
      reference,
      "without SCFA_X87_CHECKED_BUILD"
    );
  }

  /**
   * Tests that ctest may count as skipped by what they return or print. They are no GoogleTest programs, so
   * tests/may-skip.tsv has no rows for them.
   */
  Breaches SkipsOutsideTheList(
    const Texts& texts
  )
  {
    static const std::map<std::string, const char*> known{
      {"dynamic_lights_stock", "the game's effect files, on a computer of our own alone (tests/stock_effects/StockEffects.h)"},
      {"shadow_filter_stock", "the same"},
      {"with_pull_requests_${part}", "git is older than `with` needs, which the command says too"},
      {"compiler_cache", "the build has no compiler cache"},
    };
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (!file.ends_with("CMakeLists.txt") && !file.ends_with(".cmake")) {
        continue;
      }
      for (const Command& command : ReadCMake(file, text)) {
        const std::string line = " " + Line(command) + " ";
        if (
          command.name != "set_tests_properties" ||
          (!line.contains(" SKIP_RETURN_CODE ") && !line.contains(" SKIP_REGULAR_EXPRESSION "))
        ) {
          continue;
        }
        for (const Word& word : command.words) {
          if (word.text == "PROPERTIES") {
            break;
          }
          if (!known.contains(word.text)) {
            breaches.push_back(
              {file,
               command.line,
               word.text + " may be skipped, and no list says so",
               "ctest counts it as passed, and nobody looks for it again",
               "Make it a GoogleTest program, whose skips tests/may-skip.tsv lists, or name it here with the reason"}
            );
          }
        }
      }
    }
    return breaches;
  }

  TEST(
    SkipRules,
    NoOtherTestIsSkippedInSilence
  )
  {
    ExpectKept(SkipsOutsideTheList);
  }

  TEST(
    SkipRules,
    NoOtherTestIsSkippedInSilence_FindsEach
  )
  {
    const std::string file = "tests/launch/register-tests-of-caches.cmake";
    ExpectFound(
      SkipsOutsideTheList,
      Planted(
        Checkout(), file, "set_tests_properties(compiler_cache ", "set_tests_properties(compiler_cache launch_parts "
      ),
      file,
      "launch_parts may be skipped"
    );
  }


  // The game's effect files are not ours, so a machine may lack them, and some machine has to have them
  // (https://github.com/Draiget/scfa-re/issues/1271).
  constexpr const char* kReader = "tests/stock_effects/StockEffects.h";
  constexpr const char* kWorkflow = ".github/workflows/linux-client.yml";

  Breaches EffectFilesMissedInSilence(
    const Texts& texts
  )
  {
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (file.starts_with("tests/") && !file.starts_with("tests/launch/") && file != kReader) {
        if (const std::size_t at = text.find("STOCK_FX_DIR\")"); at != std::string::npos) {
          breaches.push_back(
            {file,
             1 + static_cast<int>(std::count(text.begin(), text.begin() + static_cast<std::ptrdiff_t>(at), '\n')),
             "a test looks for the game's effect files itself",
             "it can pass without them, or with one that is missing",
             "Take them with stock_effects::Read (tests/stock_effects/StockEffects.h)"}
          );
        } else if (
          text.contains("stock_effects::Read") && !text.contains("stock_effects::kNoFolder") &&
          !text.contains("RunStock")
        ) { // the parts of a program that LightCollectorTests.cpp starts
          breaches.push_back(
            {file,
             1,
             "a test with the game's effect files does not say that it was skipped",
             "without the files it would count as passed",
             "GTEST_SKIP() << stock_effects::kNoFolder, or return stock_effects::Skipped()"}
          );
        }
      }
    }
    if (
      const auto workflow = texts.find(kWorkflow);
      workflow == texts.end() || !workflow->second.contains("SCFA_STOCK_FX_DIR=")
    ) {
      breaches.push_back(
        {kWorkflow,
         1,
         "no workflow has the game's effect files",
         "the tests that need them would be skipped on every machine",
         "Fetch them and set SCFA_STOCK_FX_DIR before ctest"}
      );
    }
    return breaches;
  }

  TEST(
    SkipRules,
    TheGamesEffectFilesAreNeverMissedInSilence
  )
  {
    Texts texts;
    ReadWhere(texts, "tests", [](const std::string& name) {
      return name.ends_with(".cpp") || name.ends_with(".h");
    });
    ReadWhere(texts, ".github/workflows", [](const std::string& name) {
      return name.ends_with(".yml");
    });
    ASSERT_TRUE(texts.contains(kReader));
    const Breaches breaches = EffectFilesMissedInSilence(texts);
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
  }

  TEST(
    SkipRules,
    TheGamesEffectFilesAreNeverMissedInSilence_FindsEachMistake
  )
  {
    const std::string file = "tests/water/WaterTests.cpp";
    const Texts right{{kWorkflow, "echo \"SCFA_STOCK_FX_DIR=x\""}};
    const auto with = [&right, &file](const char* const text) {
      Texts texts = right;
      texts[file] = text;
      return texts;
    };
    EXPECT_TRUE(EffectFilesMissedInSilence(right).empty());
    ExpectFound(EffectFilesMissedInSilence, with("std::getenv(SCFA_ENV(\"STOCK_FX_DIR\"))"), file, "itself");
    ExpectFound(EffectFilesMissedInSilence, with("stock_effects::Read(\"a.fx\")"), file, "skipped");
    ExpectFound(EffectFilesMissedInSilence, Texts{{file, ""}}, kWorkflow, "no workflow");
  }
} // namespace
