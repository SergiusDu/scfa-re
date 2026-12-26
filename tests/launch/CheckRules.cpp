// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Guards the workflow that looks whether each workflow of a pull request is connected to `scfa check`, and
// that runs the tests of this folder, both for each pull request. Its look fails when these tests no longer run, and
// these fail when it is gone or switched off. The guards are found by what they run.
//
// Engine addition: https://github.com/Draiget/scfa-re/issues/610

#include "Rules.h"

#include <algorithm>
#include <optional>
#include <sstream>
#include <string_view>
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
  /**
   * What that condition has to come to, written once more on purpose: each run here, and in a fork a start by hand
   * alone. With other words there, a push to a fork could start every check, or a pull request here none.
   */
  constexpr const char* kWhoMayStart =
    "github.repository == 'Draiget/scfa-re' || github.event_name == 'workflow_dispatch'";
  constexpr const char* kOnPurpose =
    "CONTRIBUTING.md, \"How to connect a check\", says how to change this rule on purpose";

  /**
   * A commented-out step counts as gone. A quoted scalar can contain both a `#` and a secret reference. A line with `#`
   * that names a secret stays: inside a block of text (`run: |`) it is no comment, and GitHub puts the secret there.
   */
  std::string WithoutComments(
    const std::string& yaml
  )
  {
    static const std::regex comment(
      R"re(('(?:''|[^'\n])*'|"(?:\\.|[^"\\\n])*")|(?:^|\n *| +)#(?![^\n]*\$\{\{[^\n]*\bsecrets\b)[^\n]*)re",
      std::regex::icase
    );
    return std::regex_replace(yaml, comment, "$1");
  }

  /**
   * The condition of each job that checks a pull request, from its one place, cmake/launch/workflows.cmake. "" when it
   * is gone or no longer says what kWhoMayStart says.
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
    return found[1] == kWhoMayStart ? found[1].str() : "";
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
   * Workflows that check a pull request and still run in this repository alone.
   * - `change-plan.yml` plans by the graphs that this repository's builds of master keep. A fork has none, so its plan
   *   there would always be everything.
   */
  const std::set<std::string> kHereAloneOnPurpose = {".github/workflows/change-plan.yml"};

  /**
   * A job of a workflow, read from its text without comments: two spaces before its name, four before its fields, as
   * the linters of this repository keep every workflow.
   */
  struct Job
  {
    std::string name;
    std::string condition; ///< its `if`; empty when it has none
    std::string needs;     ///< the jobs that it waits for, as they are written; left out with any of them
    bool trusted = false;  ///< it has a secret or a right to write, so it may run in this repository alone
  };

  /** A top-level `||` can bypass the repository check. An `||` inside another term is safe. */
  bool HereAlone(
    std::string_view condition
  )
  {
    constexpr std::string_view here = "github.repository == 'Draiget/scfa-re'";
    if (condition.starts_with("${{ ") && condition.ends_with(" }}")) {
      condition.remove_prefix(4);
      condition.remove_suffix(3);
    }
    bool quoted = false;
    int depth = 0;
    bool guarded = false;
    std::size_t start = 0;
    for (std::size_t i = 0; i < condition.size(); ++i) {
      const char ch = condition[i];
      if (ch == '\'') {
        quoted = !quoted;
      } else if (!quoted) {
        if (ch == '(') {
          ++depth;
        } else if (ch == ')') {
          --depth;
        } else if (depth == 0 && condition.substr(i).starts_with("||")) {
          return false;
        } else if (depth == 0 && condition.substr(i).starts_with(" && ")) {
          guarded |= condition.substr(start, i - start) == here;
          i += 3;
          start = i + 1;
        }
      }
    }
    return !quoted && depth == 0 && (guarded || condition.substr(start) == here);
  }

  /** A key of a YAML map with all that belongs to it. */
  struct Field
  {
    std::size_t at;    ///< where its line begins
    std::size_t end;   ///< behind its last line
    std::string line;  ///< what stands behind the colon
    std::string below; ///< the lines under it, each with the line break before it
  };

  /**
   * The first `key` that stands `depth` spaces deep. Lines under it that are empty or stand deeper belong to it, and a
   * list may begin right below the key. Line by line and not by std::regex: that one calls itself for each repetition,
   * and with a whole workflow the library of Windows runs out of its stack.
   */
  std::optional<Field> FieldOf(
    const std::string& text,
    const std::string_view key,
    const std::size_t depth
  )
  {
    const auto lineAt = [&](const std::size_t from) {
      return std::string_view(text).substr(from, std::min(text.find('\n', from), text.size()) - from);
    };
    for (std::size_t at = 0; at < text.size();) {
      const std::string_view line = lineAt(at);
      if (line.find_first_not_of(' ') == depth) {
        std::string_view rest = line.substr(depth);
        const char quote = rest.front() == '"' || rest.front() == '\'' ? rest.front() : '\0';
        rest.remove_prefix(quote != '\0' ? 1 : 0);
        bool found = rest.starts_with(key);
        rest.remove_prefix(found ? key.size() : 0);
        if (found && quote != '\0') {
          found = rest.starts_with(quote);
          rest.remove_prefix(found ? 1 : 0);
        }
        const std::size_t colon = found ? rest.find_first_not_of(' ') : std::string_view::npos;
        if (colon != std::string_view::npos && rest[colon] == ':') {
          const std::size_t below = at + line.size();
          std::size_t end = below;
          while (end < text.size()) {
            const std::string_view next = lineAt(end + 1);
            const std::size_t deep = next.find_first_not_of(' ');
            const bool list = deep == depth && next.substr(deep).starts_with("- ");
            if (deep != std::string_view::npos && deep <= depth && !list) {
              break;
            }
            end += 1 + next.size();
          }
          return Field{at, end, std::string(rest.substr(colon + 1)), text.substr(below, end - below)};
        }
      }
      at += line.size() + 1;
    }
    return std::nullopt;
  }

  std::string Trimmed(
    const std::string& text
  )
  {
    const std::size_t first = text.find_first_not_of(" \n");
    return first == std::string::npos ? "" : text.substr(first, text.find_last_not_of(" \n") + 1 - first);
  }

  std::vector<Job> JobsOf(
    const std::string& workflow
  )
  {
    static const std::regex kJob(R"(\n  ["']?([\w-]+)["']?: *([^\n]*))");
    static const std::regex kFolded(R"( *>[-+]? *)");
    static const std::regex kFold(R"(\n +)");
    static const std::regex kWrites(R"(:\s*["']?write\b|\bwrite-all\b)");
    static const std::regex kRightsAlias(R"((^|\s)\*[\w-]+)");
    static const std::regex kSecret(R"(\$\{\{(?:'(?:''|[^'])*'|[^'}]|\}(?!\}))*?\bsecrets\b)", std::regex::icase);
    static const std::regex kJobField(R"(\n    [^ \n])");
    static const std::regex kPrivilegedField(R"(\n    ["']?(secrets|environment|uses)["']? *:)");
    const std::optional<Field> block = FieldOf(workflow, "jobs", 0);
    if (!block || !Trimmed(block->line).empty()) {
      return {};
    }
    const auto mayWrite = [](const std::string& text, const std::size_t depth, const bool otherwise) {
      const std::optional<Field> rights = FieldOf(text, "permissions", depth);
      if (!rights) {
        return otherwise;
      }
      const std::string named = rights->line + rights->below;
      return std::regex_search(named, kWrites) || std::regex_search(named, kRightsAlias);
    };
    // Without a word on rights a job gets the repository's own choice, which may be to write.
    const std::string top = workflow.substr(0, block->at) + "\n" + workflow.substr(block->end);
    const bool allMayWrite = mayWrite(top, 0, true);
    const bool allHaveSecrets = std::regex_search(top, kSecret);
    const std::string& text = block->below;
    std::vector<Job> jobs;
    for (std::sregex_iterator it(text.begin(), text.end(), kJob), end; it != end; ++it) {
      const auto next = std::next(it);
      const auto from = static_cast<std::size_t>(it->position());
      const std::string own =
        text.substr(from, next == end ? std::string::npos : static_cast<std::size_t>(next->position()) - from);
      std::string condition;
      if (const std::optional<Field> field = FieldOf(own, "if", 4)) {
        condition = std::regex_match(field->line, kFolded)
          ? Trimmed(std::regex_replace(Trimmed(field->below), kFold, " "))
          : Trimmed(field->line);
      }
      const std::optional<Field> needs = FieldOf(own, "needs", 4);
      // A caller can pass secrets and an environment can supply them. Both are privileged even with a read token.
      jobs.push_back(
        {(*it)[1],
         std::move(condition),
         needs ? needs->line + needs->below : "",
         (*it).length(2) != 0 || !std::regex_search(own, kJobField) || allHaveSecrets ||
           std::regex_search(own, kSecret) || std::regex_search(own, kPrivilegedField) || mayWrite(own, 4, allMayWrite)}
      );
    }
    return jobs;
  }

  void CompareForkGuide(
    const Texts& checkout,
    std::set<std::string> unavailable,
    Breaches& breaches
  )
  {
    constexpr const char* file = "CONTRIBUTING.md";
    constexpr std::string_view heading = "\n### Workflows you cannot run by hand in a fork\n";
    static const std::regex row(R"(\n- \*\*([^*\n]+)\*\*: [^\n]+)");
    const auto guide = checkout.find(file);
    const std::size_t start = guide == checkout.end() ? std::string::npos : guide->second.find(heading);
    if (start != std::string::npos) {
      const std::size_t afterHeading = start + heading.size();
      const std::size_t end = guide->second.find("\n#", afterHeading);
      const std::string list = guide->second.substr(afterHeading, end - afterHeading);
      for (std::sregex_iterator it(list.begin(), list.end(), row), last; it != last; ++it) {
        if (unavailable.erase((*it)[1]) == 0) {
          breaches.push_back(
            {file,
             0,
             "extra workflow in the fork list: " + (*it)[1].str(),
             "the list must match Actions",
             "Remove its row"}
          );
        }
      }
    }
    for (const auto& name : unavailable) {
      breaches.push_back(
        {file,
         0,
         "missing workflow in the fork list: " + name,
         "the list must match Actions",
         "Add its name and reason"}
      );
    }
  }

  /**
   * The jobs of the workflows of a pull request that start for others than they should. One that only checks has the
   * condition of cmake/launch/workflows.cmake, so that a contributor can start it by hand in a fork, and a trial there
   * needs no other commit than the one that is tried. One with a secret or a right to write runs in this repository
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
         "scfa_check_condition no longer says who may start a check",
         "no pull request is checked",
         kOnPurpose}
      };
    }
    static const std::regex kResultOfAnother(R"(needs\.[\w.-]+ [!=]= '[^'|]*')");
    static const std::regex kEventMap(R"(^[ \n]*\n  ["']?[a-z_]+["']? *:)");
    static const std::regex kPullRequest(R"(\n  ["']?pull_request["']? *:)");
    static const std::regex kPrivilegedEvent(R"(\n  ["']?(pull_request_target|workflow_run)["']? *:)");
    static const std::regex kDispatch(R"(\n  ["']?workflow_dispatch["']? *:)");
    static const std::regex kName(R"((?:^|\n)name: ([^\n]+))");
    Breaches breaches;
    std::set<std::string> unavailable;
    int seen = 0;
    for (const auto& [file, text] : checkout) {
      if (!file.starts_with(".github/workflows/") || !(file.ends_with(".yml") || file.ends_with(".yaml"))) {
        continue;
      }
      const std::string plain = WithoutComments(text);
      const std::optional<Field> on = FieldOf(plain, "on", 0);
      const std::string events = on ? on->below : "";
      if (!on || !Trimmed(on->line).empty() || !std::regex_search(events, kEventMap)) {
        breaches.push_back(
          {file,
           0,
           "the workflow needs an event map",
           "the fork rule must read each event",
           "Write each event on its own line, indented two spaces"}
        );
        continue;
      }
      const bool pullRequest = std::regex_search(events, kPullRequest);
      const bool dispatch = std::regex_search(events, kDispatch);
      const std::vector<Job> jobs = JobsOf(plain);
      if (jobs.empty()) {
        breaches.push_back(
          {file, 0, "no jobs found", "the fork rule must read each job", "Write each job in its own block"}
        );
        continue;
      }
      if (!dispatch || std::ranges::all_of(jobs, [](const Job& job) {
        return HereAlone(job.condition);
      })) {
        std::smatch name;
        unavailable.insert(std::regex_search(plain, name, kName) ? name[1].str() : file);
      }
      if (!pullRequest && !dispatch && !std::regex_search(events, kPrivilegedEvent)) {
        continue;
      }
      bool checks = false;
      for (const Job& job : jobs) {
        const std::string named = "the job `" + job.name + "` ";
        if (job.trusted) {
          if (!HereAlone(job.condition)) {
            breaches.push_back(
              {file,
               0,
               named + "can use a secret or a right to write, and can start in a fork",
               "it may write there or need credentials from upstream",
               "Require github.repository == 'Draiget/scfa-re' in its condition"}
            );
          }
          continue;
        }
        if (!pullRequest || kHereAloneOnPurpose.contains(file)) {
          continue;
        }
        checks = true;
        ++seen;
        const auto here = std::ranges::find_if(jobs, [&](const Job& other) {
          return other.trusted && std::regex_search(job.needs, std::regex("\\b" + other.name + "\\b"));
        });
        if (here != jobs.end()) {
          breaches.push_back(
            {file, 0, named + "waits for `" + here->name + "`, which runs in this repository alone", why, "Part them"}
          );
        }
        const std::string both = "(" + condition + ") && ";
        // The result of a job that it needs may be asked beside the condition, or alone: when that job is left out, so
        // is this one. A job that runs always asks for itself.
        const bool right = job.condition == condition || job.condition == "always() && (" + condition + ")" ||
          (!job.needs.empty() && (job.condition.empty() || std::regex_match(job.condition, kResultOfAnother))) ||
          (!job.needs.empty() && job.condition.starts_with(both) &&
           std::regex_match(job.condition.substr(both.size()), kResultOfAnother));
        if (!right) {
          breaches.push_back(
            {file,
             0,
             named + "only checks, and its condition is `" + job.condition + "`",
             why,
             "Take the words of scfa_check_condition"}
          );
        }
      }
      if (checks && !dispatch) {
        breaches.push_back({file, 0, "nobody can start it by hand", why, "Add `workflow_dispatch:` to what starts it"});
      }
    }
    if (seen < 20) {
      breaches.push_back({kConditions, 0, "the jobs that check are no longer found", why, "Read them anew here"});
    }
    CompareForkGuide(checkout, std::move(unavailable), breaches);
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
    const char* const trusted = ".github/workflows/docs.yml";
    const std::string own = "\n    if: " + condition + "\n";
    const char* const checks = "only checks";
    expect(small, own, "\n    if: github.repository == 'Draiget/scfa-re'\n", checks);
    expect(small, own, "\n", checks);
    expect(small, own, "\n    if: false\n", checks);
    expect(small, own, "\n    if: (" + condition + ") && false\n", checks);
    expect(small, own, "\n    if: " + condition + " || true\n", checks);
    // Without the brackets the second half is asked of a start by hand alone.
    expect(parts, "(" + condition + ") &&", condition + " &&", checks);
    expect(small, "\n  workflow_dispatch:", "\n  repository_dispatch:", "nobody can start it by hand");

    const char* const writes = "a right to write";
    expect(small, own, own + "    permissions: write-all\n", writes);
    expect(small, own, own + "    permissions:\n      contents: write\n", writes);
    expect(small, own, own + "    permissions: {contents: \"write\"}\n", writes);
    expect(
      trusted,
      "\njobs:\n",
      "\njobs:\n  links:\n    needs: [pages]\n    permissions:\n      contents: read\n",
      "runs in this repository alone"
    );
    expect(small, "\non:\n", "\non: [pull_request]\n", "needs an event map");
    const std::string here = "\n    if: github.repository == 'Draiget/scfa-re'";
    expect(trusted, here + "\n", own, writes);
    expect(trusted, here + "\n", here + " || github.ref == 'refs/heads/master'\n", writes);
    expect(trusted, here + "\n", "\n", writes);
    expect(".github/workflows/pr-labels.yml", here + "\n", own, writes);
    expect(".github/workflows/pr-guards.yml", here + "\n", own, writes);

    const char* const who = "no longer says who may start a check";
    expect(kConditions, condition, "github.event_name == 'workflow_dispatch'", who);
    expect(kConditions, condition, "false", who);
    expect(kConditions, "'workflow_dispatch'", "'push'", who);
  }

  TEST(
    CheckRules,
    APrivilegedJobCannotStartInAFork
  )
  {
    constexpr const char* file = ".github/workflows/planted.yml";
    const auto workflow = [](const std::string& event, const std::string& top, const std::string& job) {
      const char* filters = event == "workflow_run" ? "    workflows: [Example]\n    types: [completed]\n" : "";
      return "name: Planted\non:\n  " + event + ":\n" + filters + "  workflow_dispatch:\n" + top +
        "jobs:\n  check:\n    if: " + kWhoMayStart + "\n" + job;
    };
    const std::string read = "permissions: {contents: read}\n";
    const std::string step = "    runs-on: ubuntu-latest\n    steps:\n      - run: echo check\n";
    const auto expect = [&](const std::string& event, const std::string& top, const std::string& job) {
      Texts planted = Checkout();
      planted[file] = workflow(event, top, job);
      SCOPED_TRACE(planted.at(file));
      ExpectFound(JobsWithAnotherCondition, planted, file, "can start in a fork");
    };
    for (const char* expression : {"secrets.X", "secrets['X']", "secrets[\"X\"]", "toJSON(secrets)"}) {
      expect("pull_request", read, step + "        env:\n          X: ${{ " + expression + " }}\n");
    }
    expect("pull_request", read, "    env:\n      X: ${{ secrets.X }}\n" + step);
    expect("pull_request", read, "    env:\n      X: \"prefix # ${{ secrets.X }}\"\n" + step);
    expect("pull_request", read + "env:\n  X: ${{ secrets.X }}\n", step);
    expect(
      "pull_request",
      read,
      step + "  other:\n    if: github.repository == 'Draiget/scfa-re'\n" + step + "env:\n  X: ${{ secrets.X }}\n"
    );
    expect("pull_request", read, "    secrets: inherit\n    uses: ./.github/workflows/called.yml\n");
    expect("pull_request", read, "    uses: owner/repo/.github/workflows/called.yml@ref\n");
    expect("pull_request", read, "    environment: deploy\n" + step);
    expect("pull_request", "permissions: write-all\n", step);
    expect("pull_request", "permissions: {\"contents\":\"write\"}\n", step);
    expect("pull_request", read, "    permissions: write-all\n" + step);
    expect(
      "pull_request",
      read,
      "    permissions:\n      contents: write\n" + step + "        env:\n          TOKEN: ${{ github.token }}\n"
    );
    expect("pull_request_target", read, "    permissions:\n      pull-requests: write\n" + step);
    // Every depth and an empty line are the same to YAML.
    expect("pull_request", read, "    permissions:\n     contents: write\n" + step);
    expect("pull_request", read, "    permissions:\n\n      contents: write\n" + step);
    expect("pull_request", "permissions:\n\n  contents: write\n", step);
    // In a block of text `#` begins no comment for GitHub.
    expect("pull_request", read, "    env:\n      X: |\n        # ${{ secrets.X }}\n" + step);
    expect("workflow_run", read, step + "        env:\n          X: ${{ secrets['X'] }}\n");

    Texts kept = Checkout();
    kept[file] = workflow(
      "pull_request",
      "permissions: write-all\n",
      "    permissions: read-all\n" + step + "        env:\n          TOKEN: ${{ github.token }}\n"
    );
    const Breaches breaches = JobsWithAnotherCondition(kept);
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
  }

  TEST(
    CheckRules,
    TheForkGuideFindsMissingAndExtraWorkflows
  )
  {
    constexpr const char* guide = "CONTRIBUTING.md";
    const Texts renamed = Planted(Checkout(), guide, "\n- **Format**: ", "\n- **Network model**: ");
    ExpectFound(JobsWithAnotherCondition, renamed, guide, "missing workflow in the fork list: Format");
    ExpectFound(JobsWithAnotherCondition, renamed, guide, "extra workflow in the fork list: Network model");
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
