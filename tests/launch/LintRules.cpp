// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// The linters and formatters (cmake/launch/lint.cmake) look at each file that git tracks, with fixed programs, and no
// setting takes away a check that finds hidden failures. What they find is their own matter: `scfa check`
// and .github/workflows/script-lint.yml run them.
#include "Rules.h"
#include "tools/project-rules/families/inputs/workflows/workflow-input.h"

#include <optional>
#include <string_view>

namespace
{
  using namespace rules;

  constexpr const char* kLint = "cmake/launch/lint.cmake";
  constexpr const char* kCheck = "cmake/launch/commands/check.cmake";
  constexpr const char* kCheckPart = "cmake/launch/check-part.cmake";
  constexpr const char* kPins = "cmake/launch/linters/requirements.txt";
  constexpr const char* kSection = "docs/rules/every-script-passes-its-linter.md says how a check is switched off";

  const std::vector<Need> kNeeds{
    {kLint,
     "_scfa_lint_sort",
     "scfa_git",
     {"tracked", "ls-files", "--cached", "--others", ":(exclude,attr:linguist-vendored)"},
     "a file on no list would never be looked at, and nobody would know"},
    {kLint,
     "_scfa_lint_sort",
     "foreach",
     {"settings", "cmake/launch/lint.cmake", "${SCFA_LINTERS}/${kind}.cmake"},
     "after a change to a setting or a version the files that did not change would have findings that nobody sees"},
    {kLint, "scfa_lint", "if", {"unsettled"}, "a new language would come in without anybody deciding who looks at it"},
    {kLint,
     "scfa_lint",
     "if",
     {"NOT", "status", "EQUAL", "0", "AND", "NOT", "with"},
     "a linter that crashes would count as one that found nothing"},
    {kLint,
     "scfa_lint",
     "if",
     {"NOT", "status", "EQUAL", "0", "AND", "NOT", "different"},
     "a formatter that crashes would count as one that found nothing"},
    {kLint,
     "scfa_lint",
     "string",
     {"APPEND", "lacking", "${kind}: ${lacks}*"},
     "a linter that is missing would count as passed"},
    {kLint,
     "_scfa_lint_has_no_empty_word",
     "if",
     {"IN_LIST", "ARGN"},
     "CMake leaves an empty word out, and the program takes the next one for it: actionlint read no workflow at all"},
    {kLint, "scfa_lint_check", "_scfa_lint_has_no_empty_word", {"${of_COMMAND}"}, "a linter would miss a word"},
    {kLint,
     "scfa_lint_format",
     "_scfa_lint_has_no_empty_word",
     {"${of_LIST};${of_TEXT}"},
     "a formatter would miss a word"},
    {kCheckPart, "scfa_check_lint", "scfa_check_left_out", {"${left_out}"}, "`check` would say that all of it ran"},
    {kCheckPart, "scfa_check_lint", "if", {"NOT", "right"}, "`check` would say \"passed\" with findings"},
    {"cmake/launch/commands/test/scripts.cmake",
     "scfa_test_scripts",
     "if",
     {"left_out", "OR", "NOT", "right"},
     "`test` would say \"passed\" with findings, or without a linter that is missing"},
    {kLint,
     "_scfa_lint_look_at_list",
     "list",
     {"REMOVE_ITEM", "now", "${before}"},
     "a file with new findings could be put on the list of those that are not clean"},
    {kLint,
     "scfa_lint",
     "_scfa_lint_wrong",
     {"*first take this line out of*"},
     "nobody would know how to format a file that cannot be formatted in part"},
  };

  TEST(
    LintRules,
    NothingIsLeftOutWithoutAWord
  )
  {
    ExpectKept([](const Texts& texts) {
      return Missing(texts, kNeeds);
    });
  }

  TEST(
    LintRules,
    NothingIsLeftOutWithoutAWord_FindsEachWord
  )
  {
    ExpectEveryWordCounts(kNeeds);
  }

  /**
   * What a settings file switches off for all files, beyond what was decided.
   */
  Breaches ChecksThatAreOffEverywhere(
    const Texts& texts
  )
  {
    struct Settings
    {
      const char* file;
      std::regex off;     ///< group 1 is the check
      std::regex decided; ///< the checks that may be off: only another way to write the same, or without a subject here
    };
    static const std::vector<Settings> settings{
      {".shellcheckrc", std::regex(R"((SC[0-9]+))"), std::regex("SC2250|SC2292")},
      {"ruff.toml",
       std::regex(R"('([A-Z]+[0-9]*)')"),
       std::regex(
         "ALL|COM812|D|D206|D300|E11[147]|ISC002|Q|W191|EM|FBT|N818|PTH|TRY003|UP031|PERF203|CPY001|C901|PLR09|"
         "PLR2004|ANN|INP001|PLC0415|T20|S101|S404|S603|S607|SLF001|PT"
       )},
      {".github/zizmor.yml", std::regex(R"(^  ([a-z-]+):)"), std::regex("anonymous-definition")},
      {"cmake/launch/linters/PSScriptAnalyzerSettings.psd1",
       std::regex(R"('(PS[A-Za-z]+)')"),
       std::regex("PSAvoidUsingWriteHost")},
    };
    Breaches breaches;
    for (const Settings& each : settings) {
      for (const auto& [number, line] : Lines(texts.at(each.file))) {
        if (line.find_first_not_of(' ') != std::string::npos && line[line.find_first_not_of(' ')] == '#') {
          continue;
        }
        for (auto it = std::sregex_iterator(line.begin(), line.end(), each.off); it != std::sregex_iterator(); ++it) {
          if (!std::regex_match((*it)[1].str(), each.decided)) {
            breaches.push_back(
              {each.file,
               number,
               (*it)[1].str() + " is off for all files",
               "nobody learns any more of a fault that it finds: hidden failures, wrong quotes, a status that nobody "
               "reads and actions without a digest reached this project through such gaps",
               std::string("Correct the place, or switch it off there with the reason. ") + kSection}
            );
          }
        }
      }
    }
    return breaches;
  }

  TEST(
    LintRules,
    NoCheckIsSwitchedOffForAllFiles
  )
  {
    ExpectKept(ChecksThatAreOffEverywhere);
  }

  TEST(
    LintRules,
    NoCheckIsSwitchedOffForAllFiles_FindsEachSetting
  )
  {
    const auto plant = [](const std::string& file, const std::string& from, const std::string& to) {
      ExpectFound(ChecksThatAreOffEverywhere, Planted(Checkout(), file, from, to), file, "is off for all files");
    };
    plant(".shellcheckrc", "disable=SC2250", "disable=SC2250,SC2312");
    plant("ruff.toml", "'S603', ", "'S603', 'S602', ");
    plant(".github/zizmor.yml", "rules:\n", "rules:\n  unpinned-uses:\n    disable: true\n");
    plant(
      "cmake/launch/linters/PSScriptAnalyzerSettings.psd1",
      "'PSAvoidUsingWriteHost'",
      "'PSAvoidUsingWriteHost', 'PSAvoidUsingEmptyCatchBlock'"
    );
  }

  /**
   * What follows the first words in <line> that switch a check off for one place; nothing: there are none.
   */
  std::optional<std::string_view> AfterSwitchingOff(
    const std::string_view line
  )
  {
    const auto withoutSpaces = [](const std::string_view text) {
      return text.substr(std::min(text.find_first_not_of(' '), text.size()));
    };
    for (auto at = line.find_first_of("#@"); at != line.npos; at = line.find_first_of("#@", at + 1)) {
      auto rest = line.substr(at);
      if (rest.starts_with("@ts-")) {
        rest.remove_prefix(4);
        for (const std::string_view word : {"nocheck", "ignore", "expect-error"}) {
          const auto after = rest.substr(std::min(word.size(), rest.size()));
          if (
            rest.starts_with(word) &&
            (after.empty() || (std::isalnum(static_cast<unsigned char>(after[0])) == 0 && after[0] != '_'))
          ) {
            return after;
          }
        }
      } else if (rest[0] == '#') {
        rest = withoutSpaces(rest.substr(1));
        for (const std::string_view word : {"shellcheck disable=", "noqa"}) {
          if (rest.starts_with(word)) {
            return rest.substr(word.size());
          }
        }
        if (
          constexpr std::string_view linter = "zizmor:";
          rest.starts_with(linter) && withoutSpaces(rest.substr(linter.size())).starts_with("ignore")
        ) {
          return rest.substr(linter.size());
        }
      }
    }
    return std::nullopt;
  }

  /**
   * Checks that are switched off at one place without a word why.
   */
  Breaches ChecksThatAreOffWithoutAReason(
    const Texts& texts
  )
  {
    constexpr std::size_t kShortestReason = 10; // with its #
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (ClassifyWorkflow(file)) {
        continue;
      }
      for (const auto& [number, line] : Lines(text)) {
        const auto after = AfterSwitchingOff(line);
        if (after && after->size() - std::min(after->find('#'), after->size()) < kShortestReason) {
          breaches.push_back(
            {file,
             number,
             "a check is switched off here without the reason",
             "the next reader cannot tell a decision from a way around a finding",
             std::string("Put it behind another #. ") + kSection}
          );
        }
      }
    }
    return breaches;
  }

  TEST(
    LintRules,
    EachCheckThatIsOffHasItsReason
  )
  {
    ExpectKept(ChecksThatAreOffWithoutAReason);
  }

  TEST(
    LintRules,
    EachCheckThatIsOffHasItsReason_FindsEachKind
  )
  {
    ExpectFound(
      ChecksThatAreOffWithoutAReason,
      Planted(Checkout(), "tools/perf/perf.sh", "", "# shellcheck disable=SC2086\n"),
      "tools/perf/perf.sh",
      "without the reason"
    );
    for (const std::string off :
         {"#shellcheck disable=SC2086",
          "call # noqa",
          "# a word # noqa: E501 # short",
          "uses: x # zizmor:  ignore[unpinned-uses]",
          "// @ts-ignore",
          "@ts-ignored @ts-expect-error: x",
          "// @ts-nocheck # short"}) {
      EXPECT_EQ(ChecksThatAreOffWithoutAReason({{"tools/planted.sh", off + "\n"}}).size(), 1U) << off;
    }
    for (const std::string right :
         {"# shellcheck disable=SC2086 # the words are split on purpose",
          "// @ts-ignore # the page has no types",
          "@ts-ignored",
          "# zizmor: a linter",
          "# noq"}) {
      EXPECT_TRUE(ChecksThatAreOffWithoutAReason({{"tools/planted.sh", right + "\n"}}).empty()) << right;
    }
  }

  /**
   * Whether a line names one release, perhaps for some systems alone, and goes on in the next line with its digests.
   */
  bool NamesItsRelease(
    const std::string& line
  )
  {
    const auto equal = line.find("==");
    if (equal == std::string::npos || !line.ends_with(" \\")) {
      return false;
    }
    const auto end = line.find(' ', equal);
    const std::string systems = line.substr(end, line.size() - 1 - end);
    return end > equal + 2 && (systems == " " || (systems.starts_with(" ; ") && !systems.contains('\\')));
  }

  /**
   * Programs that are fetched without a digest, so that somebody else decides what runs here.
   */
  Breaches ProgramsWithoutADigest(
    const Texts& texts
  )
  {
    static const std::string why = "whoever changes the file at its source then runs code on each developer's computer";
    Breaches breaches;
    for (const char* const pins : {kPins}) {
      for (const auto& [number, line] : Lines(texts.at(pins))) {
        if (!line.empty() && line[0] != '#' && line[0] != ' ' && !NamesItsRelease(line)) {
          breaches.push_back(
            {pins, number, line + " has no digest", why, "Make the file again as its first lines say"}
          );
        }
      }
    }
    for (const auto& [file, text] : texts) {
      if (!file.starts_with("cmake/launch/linters/") || !file.ends_with(".cmake")) {
        continue;
      }
      for (const Command& command : ReadCommands(file, text)) {
        if (command.name != "scfa_lint_archive") {
          continue;
        }
        std::map<std::string, std::string> addresses; // of its row, by their systems
        std::set<std::string> digests;                // the systems that have a whole one
        for (const Command& row : CMakeCommands(texts, "cmake/settings/tools.cmake")) {
          if (row.name != "scfa_tool" || row.At(0) != "ALL" || row.At(1) != command.At(0)) {
            continue;
          }
          for (std::size_t i = 2; i + 2 < row.words.size(); ++i) {
            const std::string& digest = row.At(i + 2);
            if (row.At(i) == "URL") {
              addresses[row.At(i + 1)] = digest;
            } else if (
              row.At(i) == "SHA256" && digest.size() == 64 &&
              digest.find_first_not_of("0123456789abcdef") == std::string::npos
            ) {
              digests.insert(row.At(i + 1));
            }
          }
        }
        std::map<std::string, std::string> archives;                // by their systems
        for (std::size_t i = 3; i < command.words.size(); i += 2) { // <name> URL <url>, then <system> <file>
          archives[command.At(i)] = command.At(i + 1);
        }
        if (archives.empty()) { // <name> alone: the row has the address for each system
          archives = addresses;
        }
        if (archives.empty()) {
          breaches.push_back(
            {file, command.line, command.At(0) + " has no address", why, "Write it into the row, or into this command"}
          );
        }
        for (const auto& [system, archive] : archives) {
          if (!digests.contains(system)) {
            breaches.push_back(
              {file,
               command.line,
               archive + " has no SHA-256",
               why,
               "Write it as SHA256 " + system + " into the row ALL " + command.At(0) + " of cmake/settings/tools.cmake"}
            );
          }
        }
      }
    }
    return breaches;
  }

  TEST(
    LintRules,
    EachProgramHasItsDigest
  )
  {
    ExpectKept(ProgramsWithoutADigest);
  }

  TEST(
    LintRules,
    EachProgramHasItsDigest_FindsEachMistake
  )
  {
    for (const char* const pins : {kPins}) {
      ExpectFound(ProgramsWithoutADigest, Planted(Checkout(), pins, "", "black==26.1.0\n"), pins, "no digest");
    }
    const std::string file = "cmake/launch/linters/workflows.cmake";
    ExpectFound(
      ProgramsWithoutADigest,
      Planted(Checkout(), "cmake/settings/tools.cmake", "SHA256 linux-arm64 3", "SHA256 linux-arm64 latest"),
      file,
      "has no SHA-256"
    );
    const std::string scripts = "cmake/launch/linters/javascript.cmake";
    ExpectFound(
      ProgramsWithoutADigest,
      Planted(Checkout(), "cmake/settings/tools.cmake", "SHA256 linux-arm64 4a04", "SHA256 linux-arm64 latest"),
      scripts,
      "has no SHA-256"
    );
    ExpectFound(
      ProgramsWithoutADigest,
      Planted(Checkout(), scripts, "scfa_lint_archive(typescript)", "scfa_lint_archive(tsgo)"),
      scripts,
      "has no address"
    );
  }
} // namespace
