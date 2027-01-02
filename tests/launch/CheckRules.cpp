// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Asks the programs that the checks start: ctest about its words and its parts, and the check of the workflows and that
// of the presets about their own proofs. What a workflow has to say is judged from its facts, without a program:
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
//
// Engine addition: https://github.com/Draiget/scfa-re/issues/610

#include "Rules.h"

#include <string>
#include <sstream>
#include <set>
#include <iterator>
#include <fstream>
#include <algorithm>
#include <charconv>
#include <optional>
#include <string_view>

namespace
{
  using namespace rules;

  /**
   * No linter knows the words of ctest, so a line in a part of `check` that it refuses would show only when its job
   * runs, and a memory job on master runs a day later. ctest reads each line here and lists only. That the line fails
   * without a test, and selects one that is registered, is the rule `workflow-test-names`.
   */
  Breaches TestCommandsThatDoNotStart(
    const Texts& checkout
  )
  {
    constexpr const char* kUnseen = "a job that starts no test finds no fault";
    Breaches breaches;
    int seen = 0;
    for (const auto& [file, text] : checkout) {
      if (!file.starts_with("cmake/launch/checks/")) {
        continue;
      }
      for (const auto& command : ReadCMake(file, text)) {
        if (command.At(0) != "ctest") {
          continue;
        }
        ++seen;
        std::string words;
        for (std::size_t at = 1; at < command.words.size(); ++at) {
          const auto& word = command.words[at];
          if (word.text == "--no-tests=error") {
            continue; // the build of this test need not have tests of another system
          }
          if (word.text == "--test-dir" && at + 1 < command.words.size()) {
            ++at;
            continue;
          }
          const std::size_t quote = word.quoted ? 1 : 0;
          words += word.text == "${SCFA_CHECK_JOBS}"
            ? " 1"
            : " " + text.substr(word.begin - quote, word.end - word.begin + 2 * quote);
        }
        const std::string said = Output("ctest --test-dir \"" + rules::BuildFolder() + "\" -N" + words);
        if (
          said.contains("ended with a failure") || said.contains("Error") || said.contains("RegularExpression") ||
          !said.contains("Total Tests")
        ) {
          breaches.push_back(
            {file, command.line, "ctest refuses its words: " + said.substr(0, 300), kUnseen, "Start it as it stands."}
          );
        }
      }
    }
    if (seen == 0) {
      breaches.push_back(
        {"cmake/launch/checks", 0, "this test no longer sees the lines of ctest", kUnseen, "Mend this test."}
      );
    }
    return breaches;
  }

  /**
   * Why the parts of the test <name> in <ctest>, what `ctest --show-only=json-v1` says of them, leave a case out, or
   * "". GoogleTest gives each case to one of GTEST_TOTAL_SHARDS parts, so each part has to be there with the same
   * total.
   */
  std::string PartsLeftOut(
    const std::string& ctest,
    const std::string& name = "launch",
    const bool optional = false
  )
  {
    const auto parseNumber = [](std::string_view value) -> std::optional<int> {
      int number = 0;
      const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), number);
      if (error == std::errc{} && end == value.data() + value.size() && number >= 0) {
        return number;
      }
      return std::nullopt;
    };
    const auto parsed = scfa::online::ParseJson(ctest);
    const auto* tests = parsed ? parsed->Get("tests") : nullptr;
    if (tests == nullptr || tests->kind != scfa::online::JsonNode::Kind::Array) {
      return "ctest did not return its test registrations";
    }
    const std::string prefix = name + "_";
    std::vector<const scfa::online::JsonNode*> matching;
    for (const auto& test : tests->items) {
      const std::string partName = test.String("name");
      const auto suffix = std::string_view(partName).substr(std::min(prefix.size(), partName.size()));
      if (partName.starts_with(prefix) && !suffix.empty() && std::ranges::all_of(suffix, AsciiDigit)) {
        matching.push_back(&test);
      }
    }
    if (matching.empty()) {
      return optional ? "" : "ctest has no part of " + name;
    }
    const int count = static_cast<int>(matching.size());
    std::set<int> parts;
    std::set<int> indexes;
    for (const auto* test : matching) {
      const auto part = parseNumber(std::string_view(test->String("name")).substr(prefix.size()));
      if (!part || *part < 1 || *part > count || !parts.insert(*part).second) {
        return "a part is there twice or not at all";
      }
      std::vector<int> totals;
      std::vector<int> indices;
      if (const auto* properties = test->Get("properties")) {
        for (const auto& property : properties->items) {
          const auto* value = property.Get("value");
          if (property.String("name") != "ENVIRONMENT" || value == nullptr) {
            continue;
          }
          for (const auto& item : value->items) {
            constexpr std::string_view totalKey = "GTEST_TOTAL_SHARDS=";
            constexpr std::string_view indexKey = "GTEST_SHARD_INDEX=";
            const std::string_view entry = item.text;
            if (entry.starts_with(totalKey)) {
              totals.push_back(parseNumber(entry.substr(totalKey.size())).value_or(-1));
            } else if (entry.starts_with(indexKey)) {
              indices.push_back(parseNumber(entry.substr(indexKey.size())).value_or(-1));
            }
          }
        }
      }
      if (totals.size() != 1 || totals.front() != count) {
        return "not every part divides the cases by " + std::to_string(count);
      }
      if (
        indices.size() != 1 || indices.front() < 0 || indices.front() >= count ||
        !indexes.insert(indices.front()).second
      ) {
        return "a part is there twice or not at all";
      }
    }
    return "";
  }

  TEST(
    CheckRules,
    ThePartsOfLaunchHaveEachCase
  )
  {
    const std::string said = Output("ctest --test-dir \"" + rules::BuildFolder() + "\" --show-only=json-v1");
    EXPECT_EQ(PartsLeftOut(said), "") << said;
    // The others in parts (cmake/base/marks/test-parts.cmake). Not every build has their programs.
    for (const std::string name : {"math_dump", "online", "lua_gc"}) {
      EXPECT_EQ(PartsLeftOut(said, name, true), "") << name;
    }
  }

  TEST(
    CheckRules,
    ThePartsOfLaunchHaveEachCase_FindsEachWithout
  )
  {
    const auto part = [](const int name, const int total, const int index) {
      return "{\"name\":\"launch_" + std::to_string(name) +
        "\",\"properties\":[{\"name\":\"ENVIRONMENT\",\"value\":["
        "\"GTEST_TOTAL_SHARDS=" +
        std::to_string(total) + "\",\"GTEST_SHARD_INDEX=" + std::to_string(index) + "\"]}]}";
    };
    const auto tests = [](const std::string& rows) {
      return "{\"tests\":[" + rows + "]}";
    };
    EXPECT_EQ(PartsLeftOut(tests(part(1, 2, 0) + "," + part(2, 2, 1))), "");
    EXPECT_NE(PartsLeftOut(""), "");
    EXPECT_NE(PartsLeftOut(tests(part(1, 2, 0))), "") << "a part that is gone";
    EXPECT_NE(PartsLeftOut(tests(part(1, 2, 0) + "," + part(2, 2, 0))), "") << "one shard twice";
    EXPECT_NE(PartsLeftOut(tests(part(1, 2, 0) + "," + part(2, 3, 1))), "") << "another total";
    EXPECT_NE(PartsLeftOut(tests(part(1, 2, 0) + ",{\"name\":\"launch_2\"}")), "") << "a part without its number";
    EXPECT_NE(PartsLeftOut(tests(part(1, 2, 0) + "," + part(2, 2, 1)), "online"), "") << "the parts of another test";
    EXPECT_NE(PartsLeftOut(tests(part(1, 2, 0) + "," + part(1, 2, 1))), "") << "two shards under one part name";
  }

  TEST(
    CheckRules,
    EachTestCommandOfAWorkflowStarts
  )
  {
    ExpectKept(TestCommandsThatDoNotStart);
  }

  TEST(
    CheckRules,
    EachTestCommandOfAWorkflowStarts_FindsEach
  )
  {
    static constexpr const char* part = "cmake/launch/checks/check-files.cmake";
    const auto expect = [](const std::string& from, const std::string& to) {
      SCOPED_TRACE(to);
      // One part is enough for a plant: each line of ctest is a start of its own.
      const Texts only{{part, Checkout().at(part)}};
      ExpectFound(TestCommandsThatDoNotStart, Planted(only, part, from, to), part, "ctest refuses its words");
    };
    expect("--no-tests=error --parallel ", "--no-tests=error --parallels ");
    expect("--output-on-failure", "--output-of-failure");
    expect("\"^Engine$\"", "\"^(Engine$\"");
  }

  TEST(
    CheckRules,
    TheCheckOfTheWorkflowsFindsEachMistake
  )
  {
    // It plants them itself, in the files that are there, and reads and prints only.
    const std::string said =
      Prints("-DPROVE=ON -P \"" + (kSource / "cmake/launch/check-files.cmake").generic_string() + "\"");
    EXPECT_TRUE(
      std::ranges::any_of(Lines(said), [](const auto& indexed) {
      const std::string_view line = indexed.second;
      const auto space = line.find(' ');
      return space != std::string_view::npos && space >= 2 && line.front() != '0' &&
        std::ranges::all_of(line.substr(0, space), AsciiDigit) &&
        line.substr(space).starts_with(" mistakes were planted, and each was found.");
    })
    ) << said;
  }

  /**
   * It deletes folders in a place that may hold other things, and its logs are all that tells why it failed.
   */
  TEST(
    CheckRules,
    TheCheckOfThePresetsDeletesItsOwnFolderAlone
  )
  {
    const auto said = [](const std::string& of) {
      return Prints(
        "-DCASE=" + of + " \"-DSCRATCH=" + rules::BuildFolder() + "/tests/launch/check-presets\" -P \"" +
        (kSource / "tests/launch/check-presets.cmake").generic_string() + "\""
      );
    };
    const std::string right = said("right");
    EXPECT_TRUE(right.contains("Right: ") && right.contains("a warning, with [a] bracket")) << right;
    EXPECT_TRUE(right.ends_with("left: 2 folders, 0 logs, 0 builds\n")) << right;
    EXPECT_TRUE(right.contains("-play.TWO") && !right.contains(".ONE")) << right; // the mode that no preset has
    const std::string wrong = said("wrong");
    EXPECT_TRUE(wrong.contains("Not as it should be: ") && wrong.contains("The logs are in")) << wrong;
    EXPECT_TRUE(wrong.ends_with("left: 3 folders, 2 logs, 0 builds\n")) << wrong;
    const std::string worker = said("worker");
    EXPECT_TRUE(worker.contains("ended badly") && worker.contains("The logs are in")) << worker;
    EXPECT_TRUE(worker.ends_with("left: 3 folders, 1 logs, 0 builds\n")) << worker;
    const std::string path = said("path");
    EXPECT_TRUE(path.contains("is no name for a preset")) << path;
    EXPECT_TRUE(path.ends_with("left: 2 folders, 0 logs, 0 builds\n")) << path;
    for (const std::string& one : {right, wrong, worker, path}) {
      EXPECT_FALSE(one.contains("IS GONE")) << one;
    }
  }
} // namespace

namespace
{
  /**
   * The parts whose tests `plan`, a build.ninja, cannot build: their targets are gone, and `scfa test <how> <part>`
   * fails.
   */
  std::set<std::string> PartsWithoutTheirTarget(
    const std::string& tests, ///< tests-by-part.txt: `<part> <program>` in each line
    const std::string& plan
  )
  {
    std::set<std::string> without;
    std::istringstream lines(tests);
    for (std::string part, program; lines >> part >> program;) {
      if (!plan.contains("\nbuild scfa_tests_" + part + ":")) {
        without.insert(part);
      }
    }
    return without;
  }
} // namespace

TEST(
  CheckRules,
  EachPartWithTestsHasTheTargetThatTheCommandAsksFor
)
{
  const auto read = [](const char* const name) {
    std::ifstream stream(rules::BuildFolder() + "/" + name, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(stream), {});
  };
  const std::string tests = read("tests-by-part.txt");
  ASSERT_TRUE(tests.contains("tools scfa_launch_tests")) << tests;
  EXPECT_EQ(PartsWithoutTheirTarget(tests, read("build.ninja")), std::set<std::string>{})
    << "Look at _scfa_add_tests_by_part in cmake/programs/test-programs.cmake.";
  // As it happened: the list of the parts was empty in the configure, and no part had a target.
  EXPECT_EQ(
    PartsWithoutTheirTarget("game one\ntools two\n", "\nbuild scfa_tests: phony\n"),
    (std::set<std::string>{"game", "tools"})
  );
  const std::string& known = rules::Checkout().at("cmake/settings/parts.cmake");
  std::istringstream lines(tests);
  for (std::string part, program; lines >> part >> program;) {
    EXPECT_TRUE(known.contains("\nscfa_part(" + part + " ")) << part << " is no part of cmake/settings/parts.cmake";
  }
}
