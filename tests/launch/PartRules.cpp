// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
/**
 * `scfa <do> <how> <what>` guesses nothing and says little.
 *
 * What the commands can do stands in one table, cmake/settings/parts.cmake. These rules look at the whole table, at
 * every command that a guide shows, and at how much a command prints when no person watches: each line there costs
 * whoever reads it, and an assistant pays for it again with every further step.
 *
 * docs/rules/a-command-says-what-it-does-and-guesses-nothing.md, docs/rules/a-program-prints-only-what-one-acts-on.md
 */

#include "Rules.h"

#include <algorithm>
#include <filesystem>
#include <format>
#include <fstream>
#include <future>
#include <map>
#include <optional>
#include <ranges>
#include <regex>
#include <set>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

namespace
{
  std::string Script(
    const std::string& name
  )
  {
    return "-P \"" + (rules::kSource / "tests/launch" / name).generic_string() + "\"";
  }

  /**
   * A folder for one test's files, outside the checkout.
   */
  std::string Work(
    const std::string& name
  )
  {
    return rules::WorkFolder(name).generic_string();
  }

  std::ptrdiff_t Lines(
    const std::string& text
  )
  {
    return std::ranges::count(text, '\n');
  }

  /**
   * The commands that a text shows as code: `scfa build dev`, without those that hold a placeholder.
   */
  std::set<std::string> CommandsIn(
    const std::string& text
  )
  {
    static const std::regex shown(R"re(`(?:\./|sh \./)?scfa(?:\.cmd)? ([a-z][^`<>\n]*)`)re");
    std::set<std::string> found;
    for (std::sregex_iterator at(text.begin(), text.end(), shown), end; at != end; ++at) {
      std::string words = (*at)[1];
      if (const std::size_t dry = words.find("--dry-run"); dry != std::string::npos) {
        words.erase(dry, std::string_view("--dry-run").size());
      }
      // Which code a line is about is read before its other words: LineRules has that.
      words = std::regex_replace(words, std::regex(" with( [0-9]+)+| --trust=[a-z,]+"), "");
      if (!words.contains("...")) {
        found.insert(words.substr(0, words.find(" #")));
      }
    }
    return found;
  }

  /**
   * The commands that a script tells somebody to type: `${SCFA_COMMAND} test dev`, without those it puts together.
   */
  std::set<std::string> CommandsInMessages(
    const std::string& text
  )
  {
    static const std::regex shown(
      R"re(\$\{SCFA_COMMAND\} ((?:build|test|play|debug|perf|package)(?: -{0,2}[a-z][a-z-]*)*)(?=[^ $a-z-]| [^$a-z-]))re"
    );
    std::set<std::string> found;
    for (std::sregex_iterator at(text.begin(), text.end(), shown), end; at != end; ++at) {
      found.insert(std::regex_replace((*at)[1].str(), std::regex(" with$"), "")); // its numbers are no words
    }
    return found;
  }

  /**
   * What `scfa` answers to <words> on one of the systems, or "" when one of them runs it.
   */
  std::string Refused(
    const std::string& words
  )
  {
    std::string said;
    for (const std::string host : {"macos-arm64", "windows-x64"}) {
      said = rules::Prints("-DHOST=" + host + " " + Script("words.cmake") + " -- " + words);
      if (!said.contains("Write: ") && !said.contains("There is no")) {
        return "";
      }
    }
    return said.substr(0, said.find("\n(it ended with a failure)"));
  }
} // namespace

TEST(
  PartRules,
  EachCombinationRunsOrSaysWhy
)
{
  const std::string said = rules::Prints(Script("table.cmake"));
  auto result = std::string_view(said);
  if (result.starts_with('\n')) {
    result.remove_prefix(1);
  }
  EXPECT_TRUE(
    result.size() == std::string_view("1234 combinations\n").size() && result[0] != '0' &&
    std::ranges::all_of(result.substr(0, 4), rules::AsciiDigit) && result.substr(4) == " combinations\n"
  )
    << said
    << "\nGive each a row in cmake/settings/parts.cmake: what is built, `yes`, or \"-- <reason>\". Why: "
       "docs/rules/a-command-says-what-it-does-and-guesses-nothing.md";
}

TEST(
  PartRules,
  EachCombinationRunsOrSaysWhy_FindsEachWay
)
{
  const auto planted = [](const std::string& code) {
    return rules::Prints("\"-DPLANT=" + code + "\" " + Script("table.cmake"));
  };
  EXPECT_TRUE(planted("scfa_part(moon x)").contains("no cell: build dev moon"));
  EXPECT_TRUE(planted("scfa_how(slow x)").contains("no cell: test slow game"));
  EXPECT_TRUE(planted("scfa_cells(build game HOW dev ELSE yes)").contains("two cells: build dev game"));
  EXPECT_TRUE(planted("scfa_cells(build moon HOW dev ELSE yes)").contains("no part moon"));
  EXPECT_TRUE(planted("list(REMOVE_ITEM SCFA_PARTS editor)").contains("gone: `scfa build dev editor` on WINDOWS"));
  EXPECT_TRUE(planted("list(REMOVE_ITEM SCFA_HOWS races)").contains("gone: `scfa test races "));
}

TEST(
  PartRules,
  EachWrittenCommandRuns
)
{
  std::set<std::string> commands;
  std::vector<std::filesystem::path> guides{rules::kSource / "README.md", rules::kSource / "CONTRIBUTING.md"};
  for (const auto& entry : std::filesystem::recursive_directory_iterator(rules::kSource / "docs")) {
    if (entry.path().extension() == ".md") {
      guides.push_back(entry.path());
    }
  }
  for (const std::filesystem::path& guide : guides) {
    std::ifstream file(guide);
    const std::string text(std::istreambuf_iterator<char>(file), {});
    commands.merge(CommandsIn(text));
  }
  for (const auto& entry : std::filesystem::recursive_directory_iterator(rules::kSource / "cmake" / "launch")) {
    if (entry.path().extension() == ".cmake") {
      std::ifstream file(entry.path());
      const std::string text(std::istreambuf_iterator<char>(file), {});
      commands.merge(CommandsInMessages(text));
    }
  }
  EXPECT_GT(commands.size(), 40U);
  // Each is a program that only reads: as many at a time as this computer has threads.
  std::vector<std::pair<std::string, std::future<std::string>>> running;
  const std::size_t threads = std::max(1U, std::thread::hardware_concurrency());
  const auto end = [&] {
    EXPECT_EQ(running.front().second.get(), "") << "A guide shows `scfa " << running.front().first << "`.";
    running.erase(running.begin());
  };
  for (const std::string& words : commands) {
    if (running.size() >= threads) {
      end();
    }
    running.emplace_back(words, std::async(std::launch::async, Refused, words));
  }
  while (!running.empty()) {
    end();
  }
}

TEST(
  PartRules,
  EachWrittenCommandRuns_FindsOneThatDoesNot
)
{
  EXPECT_EQ(
    CommandsIn("`scfa build <how>`, `./scfa test dev server # x` and `scfa.cmd play --dry-run dev`").size(), 2U
  );
  EXPECT_EQ(
    CommandsInMessages("\"${SCFA_COMMAND} test replays dev\" ${SCFA_COMMAND} test ${how} ${SCFA_COMMAND} play dev."),
    (std::set<std::string>{"test replays dev", "play dev"})
  );
  EXPECT_NE(Refused("test replays dev"), "");
  EXPECT_NE(Refused("perf release"), "");
  EXPECT_NE(Refused("build dev moon"), "");
  EXPECT_NE(Refused("fly"), "");
  EXPECT_EQ(Refused("test dev server -R x"), "");
  // A match on a server of one's own (issue #977).
  EXPECT_EQ(Refused("play dev server --ais 0"), "");
  EXPECT_EQ(Refused("play dev server --ais 15 --map scmp_009"), "");
}

/**
 * "Only these again: ..." stands under a build that failed, so it has to be a line that runs and makes the same build.
 */
TEST(
  PartRules,
  ABuildThatFailedNamesALineThatRuns
)
{
  // the systems with `test memory`
  for (const std::string host : {"macos-arm64", "linux-x64", "linux-arm64", "windows-x64"}) {
    const std::string said = rules::Prints("-DHOST=" + host + " " + Script("again.cmake"));
    EXPECT_TRUE(said.contains("memory: test memory -N\n") && !said.contains("(it ended with a failure)"))
      << host << "\n"
      << said;
  }
}

TEST(
  PartRules,
  OnlyListingTheTestsKeepsTheCountsOfCoverage
)
{
  const std::string script =
    "-DSCFA_HOST=linux-x64 " + Script("../../cmake/launch/scfa.cmake") + " -- --dry-run test coverage";
  EXPECT_TRUE(rules::Prints(script).contains("tmp/coverage/raw"));
  for (const std::string lists : {" -N", " --show-only=json-v1"}) {
    const std::string said = rules::Prints(script + lists);
    EXPECT_TRUE(said.contains("ctest") && !said.contains("tmp/coverage")) << lists << ": " << said;
  }
}

/**
 * `package app` alone is Android's: it is the part that says so, and not a value that is called the same.
 */
TEST(
  PartRules,
  OnlyThePartAppMeansAndroid
)
{
  const std::string script =
    "-DSCFA_HOST=linux-x64 " + Script("../../cmake/launch/scfa.cmake") + " -- --dry-run package ";
  EXPECT_TRUE(rules::Prints(script + "app").contains("android-arm64"));
  const std::string value = rules::Prints(script + "--fa-lua app");
  EXPECT_TRUE(value.contains("There is no folder") && !value.contains("android-arm64")) << value;
}

/**
 * Whoever types a command as it was called before reads what it is called now, and nothing starts.
 */
TEST(
  PartRules,
  AnOldSpellingIsAnsweredWithTheNewOne
)
{
  for (const auto& [old, now] :
       {std::pair{"coverage", "test coverage"},
        std::pair{"test replays dev", "test dev replays"},
        std::pair{"build test", "test dev -N"},
        std::pair{"test release", "test dev"},
        std::pair{"test release changed", "test dev changed"},
        std::pair{"test release server", "test dev server"},
        std::pair{"build headless", "build dev headless"},
        std::pair{"package linux-x64", "package game --target linux-x64"},
        std::pair{"debug", "debug debug game"},
        std::pair{"debug /windowed 1920 1080", "debug debug game"},
        std::pair{"test", "test dev all"}}) {
    const std::string said = rules::Prints(
      "-DSCFA_HOST=macos-arm64 -P \"" + (rules::kSource / "cmake/launch/scfa.cmake").generic_string() +
      "\" -- --dry-run " + old
    );
    EXPECT_TRUE(said.contains(" " + std::string(now) + "\n")) << old << ": " << said;
    EXPECT_FALSE(said.contains("> ")) << old << " starts something: " << said;
  }
}

/**
 * A part that is asked for alone starts its own tests and no others, in each way.
 */
TEST(
  PartRules,
  EachPartStartsOnlyItsOwnTests
)
{
  struct Case
  {
    const char* words;
    const char* starts;
    const char* never;
  };
  for (const auto& [words, starts, never] :
       {Case{"test dev server", "ctest", "go test"},
        Case{"test races server", "ctest", "go test"},
        Case{"test races tools", "ctest", "unittest"},
        Case{"test dev replays", "headless", "ctest"}}) {
    const std::string said = rules::Prints(
      "-DSCFA_HOST=linux-x64 -P \"" + (rules::kSource / "cmake/launch/scfa.cmake").generic_string() +
      "\" -- --dry-run " + words
    );
    EXPECT_TRUE(said.contains(starts) && !said.contains(never)) << words << ": " << said;
  }
}

/**
 * A selection that leaves nothing to run, or that would drop a part somebody named, ends the command before it starts.
 */
TEST(
  PartRules,
  WhatWasNamedRunsOrIsRefused
)
{
  for (const std::string words :
       {"test dev game --no-cpp",
        "test memory server --no-cpp",
        "test dev game scripts -R lua",
        "test dev changed -R lua",
        "build dev game --target linux-x64 --target linux-x64",
        "package --list game"}) {
    const std::string said = rules::Prints(
      "-DSCFA_HOST=linux-x64 -P \"" + (rules::kSource / "cmake/launch/scfa.cmake").generic_string() +
      "\" -- --dry-run " + words
    );
    EXPECT_TRUE(said.contains("(it ended with a failure)") && !said.contains("> ")) << words << ": " << said;
  }
}

/**
 * ctest's own --rerun-failed passes over the parts and over -R, and runs every test when none failed.
 */
TEST(
  PartRules,
  OnlyWhatFailedAndWasAskedForRunsAgain
)
{
  const std::string work = Work("rerun");
  const auto again = [&](const std::string& asked) {
    return rules::Prints("\"-DWORK=" + work + "\" \"-DASKED=" + asked + "\" " + Script("rerun.cmake"));
  };
  EXPECT_EQ(again("server;online"), "again: server\n\n");
  EXPECT_EQ(again(""), "again: server\nlua\n\n");
  EXPECT_TRUE(again("online").contains("nothing to run again"));
}

/**
 * ctest lists a test without its program when that is not built. Left out of the chosen parts, it would count as
 * passed.
 */
TEST(
  PartRules,
  ATestWhoseProgramDidNotBuildIsNamed
)
{
  const std::string work = Work("unbuilt");
  EXPECT_EQ(
    rules::Prints("\"-DWORK=" + work + "\" " + Script("unbuilt.cmake")),
    "one;/b/one_tests;two;/b/two_tests;three;/b/three_tests;four;/b/four_tests;five;/b/five_tests\n"
  );
}

/**
 * The log of a workflow is all that one can read of it: tmp/logs is gone with the machine.
 */
TEST(
  PartRules,
  AWorkflowShowsWhatFailed
)
{
  const std::string said = rules::Prints(
    "\"-DWORK=" + Work("workflow-output") + "\" -DWORKFLOW=ON -DFAILED=1 " + Script("short-output.cmake")
  );
  EXPECT_TRUE(said.contains("Expected equality of these values:") && said.contains("Which is: 6")) << said;
}

/**
 * Without a terminal: what a script or an assistant reads.
 */
TEST(
  PartRules,
  OutputIsShort
)
{
  const std::string work = Work("short-output");
  const auto step = [&](int failed) {
    return rules::Prints(std::format("\"-DWORK={}\" -DFAILED={} {}", work, failed, Script("short-output.cmake")));
  };
  const std::string good = step(0);
  EXPECT_LE(Lines(good), 1) << good;
  EXPECT_LE(good.size(), 100U) << good;
  const auto after = [&](const std::string& words, int failed = 0) {
    return rules::Prints(
      std::format("\"-DWORK={}\" \"-DSAYS={}\" -DFAILED={} {}", work, words, failed, Script("short-output.cmake"))
    );
  };
  const std::string old = "NOTE: The game's profile: 49 % are found.";
  EXPECT_TRUE(after(old).contains(old)) << "a build with a profile that no longer fits says nothing of it";
  EXPECT_TRUE(after(old, 1).contains(old)) << "it is said once for a commit, so a build that fails has to say it too";
  EXPECT_EQ(Lines(after("NOTE: of something else")), Lines(good));
  const std::string one = step(1);
  EXPECT_LE(Lines(one), 2) << one;
  EXPECT_TRUE(one.contains("test_1") && one.contains("Suite.Case1") && one.contains("tmp/logs/")) << one;
  const std::string forty = step(40);
  EXPECT_LE(Lines(forty), 15) << forty;
  EXPECT_LE(forty.size(), 1536U) << forty << "See docs/rules/a-program-prints-only-what-one-acts-on.md";
  EXPECT_TRUE(forty.contains("40 of 134") && forty.contains("30 more")) << forty;

  for (const std::string words :
       {"build foo", "test dev moon", "perf release", "play dev editor", "test replays dev"}) {
    const std::string said = Refused(words);
    EXPECT_LE(Lines(said), 3) << said;
    EXPECT_LE(said.size(), 400U) << said;
  }

  const std::string scfa = "-P \"" + (rules::kSource / "cmake/launch/scfa.cmake").generic_string() + "\" -- ";
  const std::string help = rules::Prints(scfa + "help");
  EXPECT_LE(Lines(help), 45) << help;
  EXPECT_LE(help.size(), 2560U) << help;
  EXPECT_LE(rules::Prints(scfa + "help --json").size(), 16384U);
}

namespace
{
  /**
   * What makes ctest fail a program of GoogleTest that ran nothing.
   */
  const std::vector<rules::Need> kEmptyFails{
    {"cmake/programs/test-programs.cmake",
     "_scfa_tests_fail_when_empty",
     "file",
     {"CONFIGURE", "*GTEST_FAIL_IF_NO_TEST_LINKED} 1*", "*GTEST_FAIL_IF_NO_TEST_SELECTED} 1*"},
     "a test whose file is no longer linked, or that a filter no longer finds by its name, passes without having run"},
    {"cmake/programs/test-programs.cmake",
     "_scfa_tests_fail_when_empty",
     "set_property",
     {"DIRECTORY", "${PROJECT_SOURCE_DIR}", "TEST_INCLUDE_FILES", "${file}"},
     "ctest never reads the file"},
    {"cmake/programs/test-programs.cmake",
     "scfa_add_tests_target",
     "_scfa_tests_fail_when_empty",
     {},
     "nobody writes the file"},
  };

  /**
   * What gives the runtime of a sanitizer the program that turns an address into a function and a line.
   */
  const std::vector<rules::Need> kReportsWithNames{
    {"cmake/programs/test-programs.cmake",
     "_scfa_reports_name_functions",
     "find_program",
     {"SCFA_LLVM_SYMBOLIZER", "llvm-symbolizer", "${beside}", "REQUIRED"},
     "a report on Linux has addresses alone, and nobody can tell the fault from another one"},
    {"cmake/programs/test-programs.cmake",
     "_scfa_reports_name_functions",
     "scfa_write",
     {"${file}", "*ASAN_SYMBOLIZER_PATH}*", "*TSAN_SYMBOLIZER_PATH}*", "*${SCFA_LLVM_SYMBOLIZER}*"},
     "the runtime does not know where the program is"},
    {"cmake/programs/test-programs.cmake",
     "_scfa_reports_name_functions",
     "set_property",
     {"DIRECTORY", "${PROJECT_SOURCE_DIR}", "TEST_INCLUDE_FILES", "${file}"},
     "ctest never reads the file"},
    {"cmake/programs/test-programs.cmake",
     "scfa_add_tests_target",
     "_scfa_reports_name_functions",
     {},
     "nobody writes the file"},
  };
} // namespace

TEST(
  PartRules,
  ATestProgramThatRunsNothingFails
)
{
  rules::ExpectKept([](const rules::Texts& texts) {
    return rules::Missing(texts, kEmptyFails);
  });
  rules::ExpectEveryWordCounts(kEmptyFails);
}

TEST(
  PartRules,
  AReportNamesFunctions
)
{
  rules::ExpectKept([](const rules::Texts& texts) {
    return rules::Missing(texts, kReportsWithNames);
  });
  rules::ExpectEveryWordCounts(kReportsWithNames);
}

namespace
{
  /**
   * The rows of the tests, and the files that they are built from.
   */
  const rules::Texts& RowsAndSources()
  {
    static const rules::Texts texts = [] {
      rules::Texts all = rules::Checkout();
      rules::ReadWhere(all, "tests", [](const std::string& file) {
        return !file.starts_with("tests/launch/") &&
          (file.ends_with(".c") || file.ends_with(".cpp") || file.ends_with(".h") || file.ends_with(".mm"));
      });
      return all;
    }();
    return texts;
  }

  rules::Commands TestRows(const rules::Texts& texts)
  {
    rules::Commands rows;
    constexpr std::string_view prefix = "cmake/tests/";
    for (const auto& [file, text] : texts) {
      if (!file.starts_with(prefix) || !file.ends_with(".cmake") || file.find('/', prefix.size()) != std::string::npos) {
        continue;
      }
      for (auto& command : rules::ReadCMake(file, text)) {
        if (command.name == "scfa_test" && !std::ranges::contains(command.words, "EACH_RUN", &rules::Word::text)) {
          rows.push_back(std::move(command));
        }
      }
    }
    return rows;
  }

  /**
   * A test that asks this computer for something and does not say EACH_RUN. `scfa test` leaves a test out while all
   * that it reads is the same, and nobody reads there that a driver, a font or another program has changed.
   */
  rules::Breaches TestsThatAskAndAreLeftOut(
    const rules::Texts& texts
  )
  {
    constexpr std::string_view names[]{
      "D3D11CreateDevice", "D3D12CreateDevice", "SDL_Vulkan_LoadLibrary", "MTLCreateSystemDefaultDevice"
    };
    constexpr std::string_view calls[]{"vkCreateInstance", "popen", "SCFA_POPEN", "getaddrinfo"};
    rules::Breaches breaches;
    for (const rules::Command& command : TestRows(texts)) {
      for (const rules::Word& each : command.words) {
        const std::string& word = each.text;
        const auto source = texts.find(word);
        if (source == texts.end()) {
          continue;
        }
        const auto cpp = rules::ReadCpp(source->first, source->second, rules::CppDetail::Tokens);
        const auto& tokens = cpp.tokens;
        const auto asksHost = [&](const std::size_t at) {
          const auto token = tokens[at].text;
          const bool call = at + 1 < tokens.size() && tokens[at + 1].text == "(";
          const bool system = token == "system" && at >= 3 && tokens[at - 1].text == ":" &&
            tokens[at - 2].text == ":" && tokens[at - 3].text == "std";
          return std::ranges::contains(names, token) || (call && (system || std::ranges::contains(calls, token))) ||
            token.starts_with("\"C:/Windows/Fonts/") || token.starts_with("\"/usr/share/");
        };
        std::size_t at = 0;
        while (at < tokens.size() && !asksHost(at)) {
          ++at;
        }
        if (at < tokens.size()) {
          breaches.push_back(
            {command.file,
             command.line,
             "the test " + command.At(0) + " asks this computer (" + std::string(tokens[at].text) + " in " + word +
               ") and has no EACH_RUN",
             "it is left out while nothing that it reads changes, so nobody sees that it fails with a new driver or "
             "font",
             "Say EACH_RUN with the reason in its row. If it is a long one, give the cases that ask a test of their "
             "own: "
             "LEAVES, scfa_test_cases"}
          );
          break;
        }
      }
    }
    return breaches;
  }
} // namespace

TEST(
  PartRules,
  ATestThatAsksTheComputerRunsEachTime
)
{
  const rules::Texts& texts = RowsAndSources();
  const rules::Breaches breaches = TestsThatAskAndAreLeftOut(texts);
  EXPECT_TRUE(breaches.empty()) << rules::Tell(breaches);
  rules::ExpectFound(
    TestsThatAskAndAreLeftOut,
    rules::Planted(
      texts, "cmake/tests/render.cmake", "  EACH_RUN \"the driver of the graphics card draws", "  FIRST \"the driver of"
    ),
    "cmake/tests/render.cmake",
    "asks this computer"
  );
  rules::ExpectFound(
    TestsThatAskAndAreLeftOut,
    {{"cmake/tests/probe.cmake", "scfa_test(probe tests/Probe.cpp)"},
     {"tests/Probe.cpp", "void probe() { getaddrinfo /* system */ (nullptr, nullptr, nullptr, nullptr); }"}},
    "cmake/tests/probe.cmake",
    "getaddrinfo"
  );
}

namespace
{
  /**
   * A test that asks tests/checkout/Checkout.h for a path that its row does not name behind READS. The path stands in
   * no command, so `scfa test` would leave the test out although that file has changed.
   */
  rules::Breaches TestsThatReadUnsaid(
    const rules::Texts& texts
  )
  {
    // What each header of the tests asks for, by its name: whoever includes it asks for the same.
    std::map<std::string, std::set<std::string>> ofHeader;
    const auto askedIn = [](const rules::CppFile& cpp) {
      std::set<std::string> paths;
      const auto& tokens = cpp.tokens;
      for (std::size_t at = 0; at + 2 < tokens.size(); ++at) {
        if (tokens[at].text != "InCheckout" || tokens[at + 1].text != "(") {
          continue;
        }
        // The whole checkout is "", and so is a path that is no text here.
        const auto arg = tokens[at + 2].text;
        std::string path;
        if (arg.size() >= 2 && arg.starts_with('"') && arg.ends_with('"')) {
          path = arg.substr(1, arg.size() - 2);
        }
        while (path.ends_with('/')) {
          path.pop_back();
        }
        paths.insert(path);
      }
      return paths;
    };
    for (const auto& [file, text] : texts) {
      if (
        file.starts_with("tests/") && file.ends_with(".h") && !file.starts_with("tests/checkout/") &&
        text.contains("InCheckout")
      ) {
        const auto paths = askedIn(rules::ReadCpp(file, text, rules::CppDetail::Tokens));
        auto& found = ofHeader[file.substr(file.rfind('/') + 1)];
        found.insert(paths.begin(), paths.end());
      }
    }
    rules::Breaches breaches;
    for (const rules::Command& command : TestRows(texts)) {
      std::set<std::string> asked;
      for (const rules::Word& word : command.words) {
        const auto source = texts.find(word.text);
        if (source == texts.end() || !word.text.starts_with("tests/")) {
          continue;
        }
        const auto cpp = rules::ReadCpp(source->first, source->second, rules::CppDetail::Tokens);
        asked.merge(askedIn(cpp));
        for (const auto& include : cpp.includes) {
          if (!include.quoted || !include.path.ends_with(".h")) {
            continue;
          }
          const auto name = include.path.substr(include.path.rfind('/') + 1);
          if (const auto header = ofHeader.find(std::string(name)); header != ofHeader.end()) {
            asked.insert(header->second.begin(), header->second.end());
          }
        }
      }
      std::set<std::string> named;
      bool reads = false;
      for (const rules::Word& each : command.words) {
        const auto upper = [](char c) { return 'A' <= c && c <= 'Z'; };
        if (!each.quoted && each.text.size() > 1 && upper(each.text.front()) &&
            std::ranges::all_of(each.text, [&](char c) { return upper(c) || c == '_'; })) {
          reads = each.text == "READS";
        } else if (reads) {
          named.insert(each.text);
        }
      }
      for (const std::string& path : asked) {
        const bool said = std::ranges::any_of(named, [&](const std::string& one) {
          return one == "." || one == path || path.starts_with(one + "/");
        });
        if (!said) {
          breaches.push_back(
            {command.file,
             command.line,
             "the test " + command.At(0) + " reads " + (path.empty() ? "the checkout" : path) + " and does not say so",
             "it is left out although that file has changed, and passes with a fault",
             "Name it, or a folder above it, behind READS in the row. For the whole checkout: READS ."}
          );
        }
      }
    }
    return breaches;
  }
} // namespace

TEST(
  PartRules,
  ATestNamesWhatItReadsOfTheCheckout
)
{
  const rules::Texts& texts = RowsAndSources();
  const rules::Breaches breaches = TestsThatReadUnsaid(texts);
  EXPECT_TRUE(breaches.empty()) << rules::Tell(breaches);
  const std::string golden = "  READS tests/sim_math/golden.txt\n";
  for (const std::string other : {"", "  READS tests/sim_math/other.txt\n", "  READS tests/sim\n"}) {
    rules::ExpectFound(
      TestsThatReadUnsaid,
      rules::Planted(texts, "cmake/tests/core.cmake", golden, other),
      "cmake/tests/core.cmake",
      "the test sim_math reads tests/sim_math/golden.txt"
    );
  }
  // By way of a header, and the whole checkout.
  rules::ExpectFound(
    TestsThatReadUnsaid,
    rules::Planted(texts, "tests/lua/LuaLobbyHookSupport.h", "InCheckout(\"data", "InCheckout(\"src"),
    "cmake/tests/core.cmake",
    "the test lua reads src"
  );
  rules::ExpectFound(
    TestsThatReadUnsaid,
    rules::Planted(texts, "cmake/tests/core.cmake", "  READS .\n", "  READS src\n"),
    "cmake/tests/core.cmake",
    "the test nan_sign reads the checkout"
  );
  rules::ExpectFound(
    TestsThatReadUnsaid,
    {{"cmake/tests/probe.cmake", "scfa_test(probe tests/Probe.cpp)"},
     {"tests/Probe.cpp", "# include \"Probe.h\"\n"},
     {"tests/Probe.h", "auto path = InCheckout /* fixture */ (\"fixtures/input\");"}},
    "cmake/tests/probe.cmake",
    "the test probe reads fixtures/input"
  );
}

namespace
{
  /**
   * What the 32-bit engine, which Windows alone has, says to a macro of platform/PlatformDefines.h or to the variable
   * of the same name in CMake. Nothing: that is no such name.
   */
  std::optional<bool> OnX86(
    const std::string_view name
  )
  {
    static const std::set<std::string_view> yes{"1", "SCFA_ARCH_X86", "SCFA_ARCH_X87", "SCFA_PLATFORM_WINDOWS"};
    if (yes.contains(name)) {
      return true;
    }
    return name == "0" || name.starts_with("SCFA_ARCH_") || name.starts_with("SCFA_PLATFORM_") ? std::optional(false)
                                                                                               : std::nullopt;
  }

  /**
   * What x86 says to a condition of names, `!`, `&&` and `||`, with nothing when it depends on something else.
   */
  std::optional<bool> OnX86(
    const std::vector<std::string>& condition
  )
  {
    std::optional<bool> any = false;
    std::optional<bool> all = true;
    bool turned = false;
    const auto alternative = [&] {
      any = any == true || all == true ? std::optional(true) : any == false && all == false ? any : std::nullopt;
      all = true;
    };
    for (const std::string& word : condition) {
      if (word == "||") {
        alternative();
      } else if (word == "!") {
        turned = !turned;
      } else if (word == "(" || word == ")") {
        return std::nullopt;
      } else if (word != "&&") {
        const std::optional<bool> says = OnX86(word);
        const std::optional<bool> one = says ? std::optional(*says != std::exchange(turned, false)) : says;
        turned = false;
        all = all == false || one == false ? std::optional(false) : all == true && one == true ? all : std::nullopt;
      }
    }
    alternative();
    return any;
  }

  /**
   * The `#if`s or `if()`s around a place, and whether x86 leaves the place out.
   */
  class Around
  {
  public:
    void Take(
      const std::string_view word,
      const std::vector<std::string>& condition
    )
    {
      if (word == "if" || word == "ifdef" || word == "ifndef") {
        mOpen.push_back({});
      }
      if (mOpen.empty()) {
        return;
      }
      if (word == "endif") {
        mOpen.pop_back();
      } else if (word == "if" || word == "elif" || word == "elseif") {
        const std::optional<bool> says = OnX86(condition);
        mOpen.back().out = mOpen.back().taken || says == false;
        mOpen.back().taken |= says == true;
      } else if (word == "else") {
        mOpen.back().out = mOpen.back().taken;
      }
    }
    [[nodiscard]] bool LeftOut() const
    {
      return std::ranges::any_of(mOpen, &Branch::out);
    }

  private:
    struct Branch
    {
      bool out = false;
      bool taken = false; ///< x86 has one of the branches before
    };
    std::vector<Branch> mOpen;
  };

  struct Cases
  {
    int all = 0;
    int on_x86 = 0;
  };

  Cases CasesOf(
    const std::string& text
  )
  {
    static const std::set<std::string_view> kinds{"TEST", "TEST_F", "TEST_P", "TYPED_TEST", "TYPED_TEST_P"};
    Cases cases;
    Around around;
    std::vector<std::string> directive;
    const auto end = [&] {
      if (!directive.empty()) {
        around.Take(directive.front(), {directive.begin() + 1, directive.end()});
        directive.clear();
      }
    };
    cpp_text::Reader reader(text);
    while (const auto piece = reader.Next()) {
      if (piece->kind == cpp_text::Kind::Comment) {
        continue;
      }
      if (!piece->directive || piece->whole == "#") {
        end();
      }
      if (!piece->directive) {
        if (piece->kind == cpp_text::Kind::Name && kinds.contains(piece->whole)) {
          ++cases.all;
          cases.on_x86 += around.LeftOut() ? 0 : 1;
        }
      } else if (piece->whole != "#") {
        const bool second =
          !directive.empty() && (piece->whole == "&" || piece->whole == "|") && directive.back() == piece->whole;
        second ? directive.back() += piece->whole : directive.emplace_back(piece->whole);
      }
    }
    return cases;
  }

  /**
   * What a row of cmake/tests/ builds on a system, and the cases in it.
   */
  struct Program
  {
    std::string file;
    int line = 0;
    std::string name;
    bool out = false;  ///< x86 leaves it out
    bool wide = false; ///< its row says `ONLY 64-bit`
    bool whole = true; ///< each of its sources was found
    Cases cases;
  };

  /**
   * Whether a part of a row with these words behind ONLY or ON is there on x86: Windows alone has that engine, and the
   * words of other parts of the build say nothing of the processor.
   */
  bool ThereOnX86(
    const std::set<std::string>& words
  )
  {
    const bool system = words.contains("linux") || words.contains("macos") || words.contains("android");
    return !words.contains("64-bit") && (!system || words.contains("windows"));
  }

  Program ProgramOf(
    const rules::Texts& texts,
    const rules::Command& row
  )
  {
    const auto is_mark = [](const std::string& text) {
      return text.size() >= 2 && text[0] >= 'A' && text[0] <= 'Z' &&
        std::ranges::all_of(text.substr(1), [](const char letter) {
        return (letter >= 'A' && letter <= 'Z') || letter == '_';
      });
    };
    Program program{.file = row.file, .line = row.line, .name = row.At(0)};
    std::set<std::string> only;
    std::set<std::string> where; // the words behind the last ON
    std::string field = "SOURCES";
    for (const rules::Word& word : row.words | std::views::drop(1)) {
      if (!word.quoted && is_mark(word.text)) {
        field = word.text;
        if (field == "ON") {
          where.clear();
        }
      } else if (field == "ONLY") {
        only.insert(word.text);
      } else if (field == "ON") {
        where.insert(word.text);
      } else if (field == "SOURCES") {
        const auto found = texts.find(word.text);
        program.whole &= !word.text.starts_with("${"); // a list
        if (found != texts.end()) {
          const Cases cases = CasesOf(found->second);
          program.cases.all += cases.all;
          program.cases.on_x86 += ThereOnX86(where) ? cases.on_x86 : 0;
        }
      }
    }
    program.out = !ThereOnX86(only);
    program.wide = only.contains("64-bit");
    return program;
  }

  /**
   * The programs of tests/ that are built for a processor on which none of their cases exists, and those that the
   * 32-bit build leaves out although it has a case for them. The other systems have no 32-bit engine.
   */
  rules::Breaches BuiltWhereNothingRuns(
    const rules::Texts& texts
  )
  {
    rules::Breaches breaches;
    int seen = 0;
    for (const auto& [file, text] : texts) {
      if (!file.starts_with("cmake/tests/") || !file.ends_with(".cmake")) {
        continue;
      }
      for (const rules::Command& row : rules::ReadCMake(file, text)) {
        if (row.name != "scfa_test" || !row.function.empty()) {
          continue;
        }
        const Program program = ProgramOf(texts, row);
        seen += program.cases.all != 0 ? 1 : 0;
        if (!program.out && program.whole && program.cases.all != 0 && program.cases.on_x86 == 0) {
          breaches.push_back(
            {file,
             row.line,
             program.name + " is built for x86, where it has no case",
             "a program without a case fails there, and hides what is really red",
             "Say ONLY 64-bit in its row, with the reason"}
          );
        } else if (program.wide && program.cases.on_x86 != 0) {
          breaches.push_back(
            {file,
             row.line,
             program.name + " is left out for x86, where it has a case",
             "the case runs on 64-bit alone, and nobody notices",
             "Take 64-bit out of its ONLY, or put the case into `#if SCFA_ARCH_64BIT`"}
          );
        }
      }
    }
    if (seen < 100) {
      breaches.push_back(
        {"cmake/tests", 1, "this rule no longer sees the test programs", "it would refuse nothing", "Mend it"}
      );
    }
    return breaches;
  }
} // namespace

TEST(
  PartRules,
  AProgramIsBuiltWhereItHasACase
)
{
  const rules::Breaches breaches = BuiltWhereNothingRuns(RowsAndSources());
  EXPECT_TRUE(breaches.empty()) << rules::Tell(breaches);
}

TEST(
  PartRules,
  AProgramIsBuiltWhereItHasACase_FindsEachMistake
)
{
  const std::string list = "cmake/tests/sim.cmake";
  const auto planted = [&](const std::string& code, const std::string& only) {
    rules::Texts texts = RowsAndSources();
    texts["tests/sim/New.cpp"] = code;
    texts[list] += "scfa_test(new_case\n  SOURCES tests/sim/New.cpp\n  ENGINE none" + only + ")\n";
    return texts;
  };
  const std::string none = "new_case is built for x86, where it has no case";
  const std::string missed = "new_case is left out for x86, where it has a case";
  const std::string test = "TEST(New, Case) {}\n";
  for (const std::string condition :
       {"SCFA_ARCH_64BIT",
        "SCFA_ARCH_64BIT && SCFA_THING",
        "SCFA_ARCH_X64 || SCFA_ARCH_ARM64",
        "!SCFA_ARCH_X86",
        "SCFA_PLATFORM_LINUX /* or not */",
        "SCFA_ARCH_X86\n#else"}) {
    SCOPED_TRACE(condition);
    const std::string code = "#if " + condition + "\n" + test + "#endif\n";
    rules::ExpectFound(BuiltWhereNothingRuns, planted(code, ""), list, none);
    EXPECT_TRUE(BuiltWhereNothingRuns(planted(code + test, "")).empty());
    EXPECT_TRUE(BuiltWhereNothingRuns(planted(code + "// " + test, " ONLY 64-bit BECAUSE \"planted\"")).empty());
    rules::ExpectFound(BuiltWhereNothingRuns, planted(code + test, " ONLY 64-bit BECAUSE \"planted\""), list, missed);
  }
  for (const std::string condition :
       {"SCFA_THING", "SCFA_ARCH_64BIT || SCFA_THING", "SCFA_ARCH_X86", "SCFA_ARCH_64BIT\n#else"}) {
    SCOPED_TRACE(condition);
    EXPECT_TRUE(BuiltWhereNothingRuns(planted("#if " + condition + "\n" + test + "#endif\n", "")).empty());
  }
  // A case of Linux alone is one that x86 lacks, and a source that the row adds on Windows is one that x86 has.
  rules::ExpectFound(
    BuiltWhereNothingRuns,
    planted("#if SCFA_ARCH_64BIT\n" + test + "#endif\n", " ONLY windows linux BECAUSE \"planted\""),
    list,
    none
  );
  EXPECT_TRUE(BuiltWhereNothingRuns(planted(test, " ONLY linux BECAUSE \"planted\"")).empty());
  rules::Texts added = planted("#if SCFA_ARCH_64BIT\n" + test + "#endif\n", " ON windows SOURCES tests/sim/Added.cpp");
  added["tests/sim/Added.cpp"] = test;
  EXPECT_TRUE(BuiltWhereNothingRuns(added).empty());
  // One of the six that stood outside: https://github.com/Draiget/scfa-re/issues/1466
  const std::string& rows = RowsAndSources().at("cmake/tests/sim.cmake");
  const std::size_t kept = rows.find("scfa_test(pose_queue_kept");
  ASSERT_NE(kept, std::string::npos);
  const std::size_t only = rows.find("\n  ONLY 64-bit", kept);
  rules::Texts moved = RowsAndSources();
  moved[list].replace(only, std::string_view("\n  ONLY 64-bit").size(), "\n  ONLY windows");
  rules::ExpectFound(BuiltWhereNothingRuns, moved, list, "pose_queue_kept is built for x86");
  rules::ExpectFound(
    BuiltWhereNothingRuns, {{list, "scfa_test(a SOURCES b.cpp)\n"}}, "cmake/tests", "no longer sees"
  );
}
