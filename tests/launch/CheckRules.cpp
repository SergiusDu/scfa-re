// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Guards the workflow that looks whether each workflow of a pull request is connected to `scfa check`, and
// that runs the tests of this folder, both for each pull request. Its look fails when these tests no longer run, and
// these fail when it is gone or switched off: whoever ends one of them hears from the other. No test here names a
// workflow, except by what it runs.
//
// Engine addition: https://github.com/Draiget/scfa-re/issues/610

#include "Rules.h"

#include <sstream>
#include <utility>

namespace
{
  using namespace rules;

  constexpr const char* kPart = "cmake/launch/checks/check-files.cmake";
  constexpr const char* kConditions = "cmake/launch/workflows.cmake";
  constexpr const char* kFiles = "./scfa check check-files --job files";
  constexpr const char* kRules = "./scfa check check-files --job rules";

  /** What the part of `check` runs in each of its two jobs. */
  const std::map<std::string, std::vector<std::string>> kCommands{
    {kFiles,
     {"scfa_check_run(cmake -P cmake/launch/check-files.cmake)",
      "scfa_check_run(cmake -DPROVE=ON -P cmake/launch/check-files.cmake)"}},
    {kRules,
     {"scfa_check_run(ctest --test-dir \"${SCFA_CHECK_BUILD}\" --output-on-failure --no-tests=error"
      " --parallel \"${SCFA_CHECK_JOBS}\" --timeout 1000000000 -LE \"^Engine$\")"}},
  };
  constexpr const char* kOnPurpose =
    "CONTRIBUTING.md, \"How to connect a check\", says how to change this rule on purpose";

  /**
   * The text of a workflow without its comments, so that a step which is commented out counts as gone. It knows no
   * strings: a `#` after a blank inside quotes ends the line here too. In the lines that these tests look for, that can
   * only make a rule fail that should hold, and never the other way round.
   */
  std::string WithoutComments(
    const std::string& yaml
  )
  {
    return std::regex_replace(yaml, std::regex(R"((\n *| +)#[^\n]*)"), "");
  }

  /**
   * The condition of each job that checks a pull request, from its one place, cmake/launch/workflows.cmake. "" when it
   * is gone or no longer lets each run in this repository through.
   */
  std::string CheckCondition(
    const Texts& texts
  )
  {
    static const std::regex row(
      R"re(function\(scfa_check_condition out\)\n  set\(\$\{out\} "([^"]+)" PARENT_SCOPE\))re"
    );
    const auto file = texts.find(kConditions);
    std::smatch found;
    if (file == texts.end() || !std::regex_search(file->second, found, row)) {
      return "";
    }
    const std::string condition = found[1];
    return condition.starts_with("github.repository_owner == 'Draiget' || ") ? condition : "";
  }

  /** The workflow that runs `command` as a step, "" without one. */
  std::string WorkflowThatRuns(
    const Texts& texts,
    const std::string& command
  )
  {
    for (const auto& [file, text] : texts) {
      if (file.starts_with(".github/workflows/") && WithoutComments(text).contains("- run: " + command + "\n")) {
        return file;
      }
    }
    return "";
  }

  /**
   * The two steps run for each pull request, with all their commands, and nothing switches them off. A list of paths
   * would have to name every file that a rule reads: a pull request that changed only a workflow, a guide or the mode
   * of a script started none of these rules (https://github.com/Draiget/scfa-re/issues/825).
   */
  Breaches WaysPastTheCheck(
    const Texts& texts
  )
  {
    const std::string why =
      "what breaks a rule, such as a version in a workflow or one that `scfa check` does not know, would go "
      "unseen until somebody else's pull request fails";
    Breaches breaches;
    for (const auto& [command, commands] : kCommands) {
      const auto part = texts.find(kPart);
      const std::string all = part == texts.end() ? "" : WithoutComments(part->second);
      const std::size_t job = all.find("\nscfa_check_job(" + command.substr(command.rfind(' ') + 1) + ")\n");
      const std::string of_job =
        job == std::string::npos ? "" : all.substr(job, all.find("\nscfa_check_job(", job + 1) - job);
      for (const std::string& one : commands) {
        if (!of_job.contains("\n" + one + "\n") && !of_job.ends_with("\n" + one)) {
          breaches.push_back({kPart, 1, "`" + command + "` no longer runs " + one, why, kOnPurpose});
        }
      }
      const std::string file = WorkflowThatRuns(texts, command);
      if (file.empty()) {
        breaches.push_back(
          {".github/workflows", 1, std::string("no workflow runs `") + command + "`", why, kOnPurpose}
        );
        continue;
      }
      const std::string text = WithoutComments(texts.at(file));
      if (!std::regex_search(text, std::regex(R"(\n  pull_request: *\n+(  )?[a-z])"))) {
        breaches.push_back({file, 1, "not each pull request starts it", why, kOnPurpose});
      }
      static const std::regex off(R"(\n *(?:- )?(if: [^\n]*|continue-on-error: [^\n]*|(?:paths|branches)-ignore:))");
      for (std::sregex_iterator it(text.begin(), text.end(), off), end; it != end; ++it) {
        if ((*it)[1].str() != "if: " + CheckCondition(texts)) {
          breaches.push_back({file, 1, "`" + (*it)[1].str() + "` can switch it off", why, kOnPurpose});
        }
      }
    }
    return breaches;
  }

  /** Each input of a workflow that names what is built, and brings another commit than the branch that the run is
   * started for when nobody writes a word there. A run of a branch then built `master`, was green, and proved nothing.
   */
  Breaches InputsThatBuildAnotherCommit(
    const Texts& checkout
  )
  {
    static const std::regex use(R"(^ +(?:- )?(?:ref|REF): .*\binputs\.([\w-]+).*$)");
    static const std::regex other(R"(\binputs\.([\w-]+) \|\| ')");
    const std::string why =
      "a run that somebody starts for a branch would build another commit, and its green line would "
      "say nothing about the branch";
    Breaches breaches;
    for (const auto& [file, text] : checkout) {
      if (!file.starts_with(".github/workflows/")) {
        continue;
      }
      std::vector<std::string> lines;
      std::istringstream stream(text);
      for (std::string line; std::getline(stream, line);) {
        lines.push_back(line);
      }
      std::set<std::string> names;
      std::smatch found;
      for (std::size_t at = 0; at < lines.size(); ++at) {
        if (std::regex_match(lines[at], found, use)) {
          names.insert(found[1]);
          if (!lines[at].ends_with("|| github.sha }}")) {
            breaches.push_back(
              {file,
               static_cast<int>(at) + 1,
               lines[at] + " takes nothing when the input is empty",
               why,
               "End it with `|| github.sha }}`"}
            );
          }
        }
      }
      for (std::size_t at = 0; at < lines.size(); ++at) {
        for (const std::string& name : names) {
          if (lines[at] != "      " + name + ":") {
            continue;
          }
          for (std::size_t below = at + 1; below < lines.size() && lines[below].starts_with("        "); ++below) {
            if (lines[below].starts_with("        default:")) {
              breaches.push_back(
                {file,
                 static_cast<int>(below) + 1,
                 "the input `" + name + "` has a default",
                 why,
                 "Leave it out: empty is the branch of the run"}
              );
            }
          }
        }
        if (std::regex_search(lines[at], found, other) && names.contains(found[1])) {
          breaches.push_back(
            {file,
             static_cast<int>(at) + 1,
             "without the input `" + found[1].str() + "` it names a branch by itself",
             why,
             "Take github.ref_name"}
          );
        }
      }
    }
    return breaches;
  }

  /**
   * The jobs of the workflows of a pull request whose condition names the repository. One that only checks has the
   * condition of cmake/launch/workflows.cmake, so that a contributor can start it by hand in a fork, and a trial there
   * needs no other commit than the one that is tried. One with a secret or a writing right runs in this repository
   * alone.
   */
  Breaches JobsWithAnotherCondition(
    const Texts& checkout
  )
  {
    const std::string why =
      "a check that cannot be tried in a fork is tried in a pull request, where all others wait for it";
    const std::string condition = CheckCondition(checkout);
    if (condition.empty()) {
      return {
        {kConditions,
         0,
         "scfa_check_condition no longer lets each run in this repository through",
         "no pull request is checked",
         kOnPurpose}
      };
    }
    static const std::regex kJob(R"(\n  [\w-]+:\n)");
    static const std::regex kIf(R"(\n    if: ([^\n]*))");
    static const std::regex kWrites(R"(\n +(?!cache-mode)[\w-]+: write\b)");
    Breaches breaches;
    int seen = 0;
    for (const auto& [file, text] : checkout) {
      if (!file.starts_with(".github/workflows/") || !text.contains("\n  pull_request:")) {
        continue;
      }
      const std::string plain = WithoutComments(text);
      const std::size_t jobs = plain.find("\njobs:\n");
      if (jobs == std::string::npos) {
        continue;
      }
      const std::string head = plain.substr(0, jobs); // its rights are those of each job that names none
      const std::string all = plain.substr(jobs + 6);
      for (std::sregex_iterator it(all.begin(), all.end(), kJob), end; it != end; ++it) {
        const auto next = std::next(it);
        const auto from = static_cast<std::size_t>(it->position());
        const std::string job =
          all.substr(from, next == end ? std::string::npos : static_cast<std::size_t>(next->position()) - from);
        std::smatch found;
        if (!std::regex_search(job, found, kIf) || !found[1].str().contains("github.repository")) {
          continue;
        }
        const std::string is = found[1];
        const bool guarded =
          job.contains("secrets.") || std::regex_search(job, kWrites) || std::regex_search(head, kWrites);
        const bool byHand = is == condition || is.contains("(" + condition + ")");
        seen += byHand ? 1 : 0;
        if (guarded && is.contains("workflow_dispatch")) {
          breaches.push_back(
            {file,
             0,
             "a job with a secret or a writing right can start in a fork",
             "it writes there, or fails without the secret",
             "Say github.repository == 'Draiget/scfa-re' in its condition"}
          );
        } else if (!guarded && !byHand) {
          breaches.push_back(
            {file, 0, "a job that checks has the condition `" + is + "`", why, "Take the words of scfa_check_condition"}
          );
        }
      }
    }
    if (seen < 20) {
      breaches.push_back({kConditions, 0, "the jobs that check are no longer found", why, "Read them anew here"});
    }
    return breaches;
  }

  TEST(
    CheckRules,
    ACheckStartsByHandInAFork
  )
  {
    ExpectKept(JobsWithAnotherCondition);
  }

  TEST(
    CheckRules,
    ACheckStartsByHandInAFork_FindsEachOther
  )
  {
    const std::string condition = CheckCondition(Checkout());
    ASSERT_FALSE(condition.empty());
    const auto expect = [](const char* file, const std::string& from, const std::string& to, const std::string& part) {
      SCOPED_TRACE(file + (": " + to));
      ExpectFound(JobsWithAnotherCondition, Planted(Checkout(), file, from, to), file, part);
    };
    const char* const small = ".github/workflows/netmodel.yml";
    const char* const parts = ".github/workflows/x87-reference.yml";
    const char* const secret = ".github/workflows/docs.yml";
    const char* const writes = ".github/workflows/net-compat.yml";
    expect(
      small, "if: " + condition, "if: github.repository == 'Draiget/scfa-re'", "a job that checks has the condition"
    );
    // Without the brackets the second half is asked of a start by hand alone.
    expect(parts, "(" + condition + ") &&", condition + " &&", "a job that checks has the condition");
    // Both without the name of the repository, which a fork may have changed.
    expect(secret, "\n  pages:\n", "\n  pages:\n    if: " + condition + "\n", "a job with a secret");
    expect(writes, "if: ${{ !cancelled() && ", "if: ${{ (" + condition + ") && ", "a writing right");
    expect(kConditions, condition, "github.event_name == 'workflow_dispatch'", "no longer lets each run");
    expect(kConditions, condition, "false", "no longer lets each run");
  }

  /**
   * tmp/logs is there only after a step has written a log. One that shows the last lines of a stopped job fails without
   * it, and its own error is then the last that one reads.
   */
  Breaches LogsThatMayBeMissing(
    const Texts& checkout
  )
  {
    static const std::regex asks(R"(\n +if: [^\n]*hashFiles\('tmp/logs/\*\.log'\) != '')");
    Breaches breaches;
    for (const auto& [file, text] : checkout) {
      if (!file.starts_with(".github/workflows/") || !text.contains("tmp/logs")) {
        continue;
      }
      const std::string plain = WithoutComments(text);
      for (std::string::size_type at = plain.find("\n      - "); at != std::string::npos;) {
        const std::string::size_type next = plain.find("\n      - ", at + 1);
        const std::string one = plain.substr(at, next == std::string::npos ? next : next - at);
        if (one.contains("tmp/logs/") && !std::regex_search(one, asks)) {
          breaches.push_back(
            {file,
             0,
             "a step reads tmp/logs, and nothing asks whether it is there",
             "a job that is stopped before its first log ends with the error of that step",
             "Say if: ... && hashFiles('tmp/logs/*.log') != ''"}
          );
        }
        at = next;
      }
    }
    return breaches;
  }

  TEST(
    CheckRules,
    AStepThatShowsALogDoesWithoutOne
  )
  {
    ExpectKept(LogsThatMayBeMissing);
  }

  TEST(
    CheckRules,
    AStepThatShowsALogDoesWithoutOne_FindsOne
  )
  {
    const std::string file = ".github/workflows/asan.yml";
    ExpectFound(
      LogsThatMayBeMissing,
      Planted(Checkout(), file, "cancelled() && hashFiles('tmp/logs/*.log') != ''", "cancelled()"),
      file,
      "a step reads tmp/logs"
    );
  }

  TEST(
    CheckRules,
    ARunOfABranchBuildsThatBranch
  )
  {
    ExpectKept(InputsThatBuildAnotherCommit);
  }

  TEST(
    CheckRules,
    ARunOfABranchBuildsThatBranch_FindsEachWayToAnother
  )
  {
    const std::string empty = "Empty, it is the branch that the run is started for\n";
    for (const char* const name : {"asan", "nightly-release", "replay-check", "replay-parity"}) {
      const std::string file = std::string(".github/workflows/") + name + ".yml";
      SCOPED_TRACE(file);
      ExpectFound(
        InputsThatBuildAnotherCommit,
        Planted(Checkout(), file, empty, empty + "        default: master\n"),
        file,
        "has a default"
      );
      ExpectFound(
        InputsThatBuildAnotherCommit,
        Planted(Checkout(), file, "inputs.ref || github.sha }}", "inputs.ref }}"),
        file,
        "takes nothing when the input is empty"
      );
    }
    const std::string parity = ".github/workflows/replay-parity.yml";
    ExpectFound(
      InputsThatBuildAnotherCommit,
      Planted(Checkout(), parity, "inputs.ref || github.ref_name", "inputs.ref || 'master'"),
      parity,
      "it names a branch by itself"
    );
  }

  TEST(
    CheckRules,
    NothingGoesPastTheCheckOfTheWorkflows
  )
  {
    ExpectKept(WaysPastTheCheck);
  }

  TEST(
    CheckRules,
    NothingGoesPastTheCheckOfTheWorkflows_FindsEachWay
  )
  {
    const std::string file = WorkflowThatRuns(Checkout(), kFiles);
    ASSERT_FALSE(file.empty());
    Texts gone = Checkout();
    gone.erase(file);
    for (const auto& [command, commands] : kCommands) {
      ExpectFound(WaysPastTheCheck, gone, ".github/workflows", command);
      const Texts without = Planted(Checkout(), file, "- run: " + command + "\n", "- run: true\n");
      ExpectFound(WaysPastTheCheck, without, ".github/workflows", command);
      const Texts ignored = Planted(Checkout(), file, command + "\n", command + " || true\n");
      ExpectFound(WaysPastTheCheck, ignored, ".github/workflows", command);
      for (const std::string& one : commands) {
        ExpectFound(WaysPastTheCheck, Planted(Checkout(), kPart, one + "\n", ""), kPart, one);
        ExpectFound(WaysPastTheCheck, Planted(Checkout(), kPart, one + "\n", "# " + one + "\n"), kPart, one);
      }
    }
    for (const char* const filter : {"paths: [\"src/**\"]", "paths:\n      - \"**\"", "branches: [master]"}) {
      const std::string all = "  pull_request:\n";
      ExpectFound(WaysPastTheCheck, Planted(Checkout(), file, all, all + "    " + filter + "\n"), file, "not each");
    }
    ExpectFound(WaysPastTheCheck, Planted(Checkout(), file, "  pull_request:", "  schedule:"), file, "not each");
    for (const char* const word :
         {"if: false",
          "if: github.actor == 'somebody'",
          "if: github.event_name == 'workflow_dispatch'",
          "continue-on-error: true",
          "paths-ignore:"}) {
      ExpectFound(WaysPastTheCheck, Planted(Checkout(), file, "", std::string("\n    ") + word + "\n"), file, word);
    }
  }

  /**
   * No linter knows the words of ctest, so a line in a part of `check` that it refuses would show only when its job
   * runs, and a memory job on master runs a day later. ctest reads each line here and lists only.
   */
  Breaches TestCommandsThatDoNotStart(
    const Texts& checkout
  )
  {
    constexpr const char* kUnseen = "a job that starts no test finds no fault";
    static const std::regex start(R"(\n[^#\n]*\bctest\s+(-[^)]*)\))");
    static const std::regex folder(R"(--test-dir +\S+|\$\{SCFA_CHECK_JOBS\})");
    Breaches breaches;
    static const std::regex registered(
      R"re(\b(?:add_test\(\s*NAME +|scfa_test(?:_again|_cases|_script)?\()"?([\w.-]+))re"
    );
    static const std::regex parts(R"re(\bscfa_(?:add_test_in_parts\((\w+) |test\((\w+)[^)]* PARTS ))re");
    static const std::regex selected(R"re(-R +["']?\^([\w.-]+)\$?(["']|\s|$))re");
    std::set<std::string> tests;
    for (const auto& [file, text] : checkout) {
      if (file.ends_with("CMakeLists.txt") || file.ends_with(".cmake")) {
        for (std::sregex_iterator it(text.begin(), text.end(), registered), end; it != end; ++it) {
          tests.insert((*it)[1]);
        }
        for (std::sregex_iterator it(text.begin(), text.end(), parts), end; it != end; ++it) {
          tests.insert(((*it)[1].matched ? (*it)[1] : (*it)[2]).str() + "_"); // <name>_1 and on
        }
      }
    }
    int seen = 0;
    for (const auto& [file, text] : checkout) {
      if (!file.starts_with("cmake/launch/checks/")) {
        continue;
      }
      for (std::sregex_iterator it(text.begin(), text.end(), start), end; it != end; ++it) {
        const std::smatch& found = *it;
        const auto number = static_cast<int>(2 + std::count(text.begin(), text.begin() + found.position(), '\n'));
        ++seen;
        std::string words = std::regex_replace(found[1].str(), std::regex(R"(\s+)"), " ");
        if (std::smatch one; std::regex_search(words, one, selected) && !tests.contains(one[1])) {
          breaches.push_back(
            {file,
             number,
             "no CMakeLists.txt registers the test " + one[1].str(),
             kUnseen,
             "Write its row in cmake/tests."}
          );
        }
        const std::string all = "--no-tests=error";
        if (const auto at = words.find(all); at == std::string::npos) {
          breaches.push_back(
            {file, number, "ctest without --no-tests=error", kUnseen, "Add it: no test is no success."}
          );
        } else {
          words.erase(at, all.size()); // the build of this test need not have those of another system
        }
        words = std::regex_replace(words, folder, "");
        const std::string said = Output("ctest --test-dir \"" SCFA_TEST_BUILD "\" -N " + words);
        if (
          said.contains("ended with a failure") || said.contains("Error") || said.contains("RegularExpression") ||
          !said.contains("Total Tests")
        ) {
          breaches.push_back(
            {file, number, "ctest refuses its words: " + said.substr(0, 300), kUnseen, "Start it as it stands."}
          );
        }
      }
    }
    if (seen < 5) {
      breaches.push_back(
        {"cmake/launch/checks", 0, "this rule no longer sees the lines of ctest", kUnseen, "Mend this rule."}
      );
    }
    return breaches;
  }

  /** Why the parts of the test <name> in <ctest>, what `ctest --show-only=json-v1` says of them, leave a case out, or
   * "". GoogleTest gives each case to one of GTEST_TOTAL_SHARDS parts, so each part has to be there with the same
   * total. */
  std::string PartsLeftOut(
    const std::string& ctest,
    const std::string& name = "launch"
  )
  {
    const auto all = [&](const std::string& pattern) {
      std::multiset<int> numbers;
      const std::regex wanted(pattern);
      for (std::sregex_iterator it(ctest.begin(), ctest.end(), wanted), end; it != end; ++it) {
        numbers.insert(std::stoi((*it)[1]));
      }
      return numbers;
    };
    const std::multiset<int> parts = all("\"name\" : \"" + name + "_(\\d+)\"");
    const std::multiset<int> totals = all(R"re("GTEST_TOTAL_SHARDS=(\d+)")re");
    const std::multiset<int> indexes = all(R"re("GTEST_SHARD_INDEX=(\d+)")re");
    if (parts.empty()) {
      return "ctest has no part of " + name;
    }
    const int count = static_cast<int>(parts.size());
    if (std::cmp_not_equal(totals.count(count), count) || totals.size() != parts.size()) {
      return "not every part divides the cases by " + std::to_string(count);
    }
    std::multiset<int> wanted;
    for (int index = 0; index < count; ++index) {
      wanted.insert(index);
    }
    return indexes == wanted ? "" : "a part is there twice or not at all";
  }

  TEST(
    CheckRules,
    ThePartsOfLaunchHaveEachCase
  )
  {
    const std::string said =
      Output("ctest --test-dir \"" SCFA_TEST_BUILD "\" --show-only=json-v1 -R \"^launch_[0-9]+$\"");
    EXPECT_EQ(PartsLeftOut(said), "") << said;
    // The others in parts (cmake/base/marks/test-parts.cmake). Not every build has their programs.
    for (const std::string name : {"math_dump", "online"}) {
      const std::string of =
        Output("ctest --test-dir \"" SCFA_TEST_BUILD "\" --show-only=json-v1 -R \"^" + name + "_[0-9]+$\"");
      if (of.contains("\"" + name + "_")) {
        EXPECT_EQ(PartsLeftOut(of, name), "") << of;
      }
    }
  }

  TEST(
    CheckRules,
    ThePartsOfLaunchHaveEachCase_FindsEachWithout
  )
  {
    const auto part = [](const int name, const int total, const int index) {
      return "\"name\" : \"launch_" + std::to_string(name) + "\", \"GTEST_TOTAL_SHARDS=" + std::to_string(total) +
        "\", \"GTEST_SHARD_INDEX=" + std::to_string(index) + "\"\n";
    };
    EXPECT_EQ(PartsLeftOut(part(1, 2, 0) + part(2, 2, 1)), "");
    EXPECT_NE(PartsLeftOut(""), "");
    EXPECT_NE(PartsLeftOut(part(1, 2, 0)), "") << "a part that is gone";
    EXPECT_NE(PartsLeftOut(part(1, 2, 0) + part(2, 2, 0)), "") << "one part twice";
    EXPECT_NE(PartsLeftOut(part(1, 2, 0) + part(2, 3, 1)), "") << "another total";
    EXPECT_NE(PartsLeftOut(part(1, 2, 0) + "\"name\" : \"launch_2\"\n"), "") << "a part without its number";
    EXPECT_NE(PartsLeftOut(part(1, 2, 0) + part(2, 2, 1), "online"), "") << "the parts of another test";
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
    const auto expect = [](const char* file, const std::string& from, const std::string& to, const std::string& part) {
      SCOPED_TRACE(to);
      ExpectFound(TestCommandsThatDoNotStart, Planted(Checkout(), file, from, to), file, part);
    };
    expect(kPart, "--no-tests=error --parallel ", "--no-tests=error --parallels ", "ctest refuses its words");
    expect(kPart, "--output-on-failure", "--output-of-failure", "ctest refuses its words");
    expect(kPart, " --no-tests=error", "", "ctest without --no-tests=error");
    expect(kPart, "\"^Engine$\"", "\"^(Engine$\"", "ctest refuses its words");
    const Texts gone = Planted(Checkout(), "cmake/tests/sim.cmake", "scfa_test(keyframe_file ", "message(");
    ExpectFound(
      TestCommandsThatDoNotStart, gone, "cmake/launch/checks/windows-commands.cmake", "registers the test keyframe_file"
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
    EXPECT_TRUE(std::regex_search(said, std::regex(R"((^|\n)[1-9][0-9]+ mistakes were planted, and each was found\.)")))
      << said;
  }

  // It deletes folders in a place that may hold other things, and its logs are all that tells why it failed.
  TEST(
    CheckRules,
    TheCheckOfThePresetsDeletesItsOwnFolderAlone
  )
  {
    const auto said = [](const std::string& of) {
      return Prints(
        "-DCASE=" + of + " \"-DSCRATCH=" SCFA_TEST_BUILD "/tests/launch/check-presets\" -P \"" +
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
