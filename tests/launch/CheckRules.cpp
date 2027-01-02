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

  /**
   * A commented-out step counts as gone. A quoted scalar can contain both a `#` and a secret reference. A line with `#`
   * that names a secret stays: inside a block of text (`run: |`) it is no comment, and GitHub puts the secret there.
   * Not by one std::regex, as with FieldOf below: a quoted text of 400 signs is too long for the library of Windows.
   */
  std::string WithoutComments(
    const std::string& yaml
  )
  {
    static const std::regex secret(R"(\$\{\{[^\n]*\bsecrets\b)", std::regex::icase);
    std::string plain;
    for (std::size_t at = 0; at < yaml.size();) {
      const char sign = yaml[at];
      if (sign == '\'' || sign == '"') {
        std::size_t end = at + 1;
        while (end < yaml.size() && yaml[end] != sign && yaml[end] != '\n') {
          const bool escape = sign == '"' && yaml[end] == '\\' && end + 1 < yaml.size() && yaml[end + 1] != '\n';
          end += escape ? 2 : 1;
        }
        const bool closed = end < yaml.size() && yaml[end] == sign; // else an apostrophe, or it goes on below
        end = closed ? end + 1 : at + 1;
        plain.append(yaml, at, end - at);
        at = end;
        continue;
      }
      if (at == 0 || sign == '\n' || sign == ' ') {
        const std::size_t hash = yaml.find_first_not_of(' ', at + (sign == '\n' ? 1 : 0));
        if (hash != std::string::npos && yaml[hash] == '#') {
          const std::string line = yaml.substr(hash, std::min(yaml.find('\n', hash), yaml.size()) - hash);
          if (!std::regex_search(line, secret)) {
            at = hash + line.size();
            continue;
          }
        }
      }
      plain += sign;
      ++at;
    }
    return plain;
  }

  /**
   * A run for a push to `master` that the next push would end. With a merge every few minutes none would ever finish,
   * and nobody would hear that `master` is broken.
   */
  Breaches RunsThatAMergeEnds(
    const Texts& checkout
  )
  {
    // Only what the newest commit gives counts there: it looks again at every open pull request.
    constexpr const char* kNewestAlone = ".github/workflows/pr-labels.yml";
    static const std::regex field(R"(^ *(group|cancel-in-progress): *(.*[^ ]))");
    Breaches breaches;
    for (const auto& [file, text] : checkout) {
      if (!file.starts_with(".github/workflows/") || file == kNewestAlone) {
        continue;
      }
      std::istringstream lines(WithoutComments(text));
      std::string key; // the one at the left edge, above this line
      std::string group;
      bool pushed = false;
      int number = 0;
      for (std::string line; std::getline(lines, line);) {
        ++number;
        if (!line.empty() && line.front() != ' ') {
          key = line.substr(0, line.find(':'));
        }
        pushed = pushed || (key == "on" && line.starts_with("  push:"));
        std::smatch found;
        if (!std::regex_search(line, found, field)) {
          continue;
        }
        if (found[1] == "group") {
          group = found[2];
          continue;
        }
        const std::string cancel = found[2];
        const bool own = group.contains("github.sha") || group.contains("github.run_id");
        if (pushed && cancel != "false" && cancel != "${{ github.event_name == 'pull_request' }}" && !own) {
          breaches.push_back(
            {file,
             number,
             "the next merge ends the run of the one before: cancel-in-progress is " + cancel,
             "while merges come faster than it ends, it never says whether `master` is well",
             "write cancel-in-progress: ${{ github.event_name == 'pull_request' }}, or a group with github.sha"}
          );
        }
      }
    }
    return breaches;
  }

  TEST(
    CheckRules,
    NoMergeEndsTheRunOfTheOneBefore
  )
  {
    ExpectKept(RunsThatAMergeEnds);
  }

  TEST(
    CheckRules,
    NoMergeEndsTheRunOfTheOneBefore_FindsEachForm
  )
  {
    constexpr const char* file = ".github/workflows/planted.yml";
    const auto with = [&](const std::string& on, const std::string& group, const std::string& cancel) {
      Texts planted = Checkout();
      planted[file] = "name: Planted\non:\n" + on +
        "\npermissions:\n  contents: read\n\nconcurrency:\n  group: " + group + "\n  cancel-in-progress: " + cancel +
        "\n";
      return planted;
    };
    const auto kept = [&](const Texts& planted) {
      const Breaches breaches = RunsThatAMergeEnds(planted);
      EXPECT_TRUE(breaches.empty()) << Tell(breaches);
    };
    const std::string asked = "  pull_request:\n    paths:\n      - 'src/**'\n";
    const std::string merged = "  push:\n    branches: [master]\n";
    const std::string byBranch = "planted-${{ github.event.pull_request.number || github.ref }}";
    const std::string bySha = "planted-${{ github.event.pull_request.number || github.sha }}";
    const std::string asOthers = "${{ github.event_name == 'pull_request' }}";
    for (const std::string& on : {merged, asked + merged, merged + asked}) {
      SCOPED_TRACE(on);
      ExpectFound(RunsThatAMergeEnds, with(on, byBranch, "true"), file, "the next merge ends the run");
      ExpectFound(
        RunsThatAMergeEnds,
        with(on, byBranch, "${{ github.event_name != 'schedule' }}"),
        file,
        "the next merge ends the run"
      );
      kept(with(on, byBranch, asOthers));
      kept(with(on, byBranch, "false"));
      kept(with(on, bySha, "true"));
    }
    kept(with(asked, byBranch, "true"));
  }

  constexpr const char* kShippedForm = ".github/scripts/shipped-form.js";

  /**
   * A workflow that builds the form that people get on `master`, and whose failure opens no issue. The list of those
   * that do is WORKFLOWS in shipped-form.js, whose own test holds it to what shipped-form.yml listens to.
   */
  Breaches BuildsOfTheShippedFormThatNobodyWatches(
    const Texts& checkout
  )
  {
    static const std::regex builds(
      R"((?:--preset|PRESET:) +[^\n]*-release(?![\w-])|scfa(?:\.cmd)? (?:test shipped|package (?:game|app)))"
    );
    static const std::regex starts(R"(^  (?:push|schedule):)");
    const std::string& script = checkout.at(kShippedForm);
    const std::size_t begin = script.find("const WORKFLOWS = {");
    const std::string watched =
      begin == std::string::npos ? "" : script.substr(begin, script.find("\n};", begin) - begin);
    Breaches breaches;
    for (const auto& [file, text] : checkout) {
      if (!file.starts_with(".github/workflows/") || watched.contains("'" + file.substr(18) + "': /")) {
        continue;
      }
      std::istringstream lines(WithoutComments(text));
      std::string key; // the one at the left edge, above this line
      bool byItself = false;
      int number = 0;
      for (std::string line; std::getline(lines, line);) {
        ++number;
        if (!line.empty() && line.front() != ' ') {
          key = line.substr(0, line.find(':'));
        }
        byItself = byItself || (key == "on" && std::regex_search(line, starts));
        if (byItself && std::regex_search(line, builds)) {
          breaches.push_back(
            {file,
             number,
             "builds the form that people get on `master`, and nobody hears when that fails",
             "the next release could not be made, and the author of the change saw a green pull request",
             "add it with its job to WORKFLOWS in .github/scripts/shipped-form.js and its name to shipped-form.yml"}
          );
          break;
        }
      }
    }
    return breaches;
  }

  TEST(
    CheckRules,
    EachBuildOfTheShippedFormIsWatched
  )
  {
    ExpectKept(BuildsOfTheShippedFormThatNobodyWatches);
  }

  TEST(
    CheckRules,
    EachBuildOfTheShippedFormIsWatched_FindsEachOther
  )
  {
    constexpr const char* file = ".github/workflows/planted.yml";
    const auto with = [&](const std::string& on, const std::string& command) {
      Texts planted = Checkout();
      planted[file] = "name: Planted\non:\n" + on + "jobs:\n  one:\n    steps:\n      - run: " + command + "\n";
      return planted;
    };
    const auto kept = [&](const Texts& planted) {
      const Breaches breaches = BuildsOfTheShippedFormThatNobodyWatches(planted);
      EXPECT_TRUE(breaches.empty()) << Tell(breaches);
    };
    const std::string merged = "  push:\n    branches: [master]\n";
    const std::string nightly = "  schedule:\n    - cron: '15 2 * * *'\n";
    for (const std::string command :
         {"cmake --preset linux-clang-x64-release",
          "cmake --build --preset clang-x86-release --target scfa_launch_tests",
          "cmake --preset android-${{ matrix.abi }}-release -DSCFA_ANDROID_STATIC_EXECUTABLES=ON",
          "./scfa test shipped -R lua",
          "./scfa.cmd package game --target windows-x64"}) {
      SCOPED_TRACE(command);
      ExpectFound(BuildsOfTheShippedFormThatNobodyWatches, with(merged, command), file, "nobody hears");
      ExpectFound(BuildsOfTheShippedFormThatNobodyWatches, with(nightly, command), file, "nobody hears");
      kept(with("  pull_request:\n", command));
      kept(with("  workflow_dispatch:\n", command));
    }
    kept(with(merged, "cmake --preset linux-clang-x64-release-plain"));
    kept(with(merged, "./scfa test release"));
    ExpectFound(
      BuildsOfTheShippedFormThatNobodyWatches,
      Planted(Checkout(), kShippedForm, "  'net-compat.yml': /", "  // 'net-compat': /"),
      ".github/workflows/net-compat.yml",
      "nobody hears"
    );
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
    EXPECT_TRUE(path.contains("is no name")) << path;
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
