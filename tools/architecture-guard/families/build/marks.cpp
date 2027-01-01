// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// What is made says what it is for, by the function that asks for it; and each rule has its test.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "text-rules.h"

#include <algorithm>
#include <iterator>

namespace architecture_check
{
  namespace
  {
    bool PrivateMark(
      std::string_view text
    )
    {
      if (text.contains("/Users/") || text.contains("/home/") || text.contains("$ENV{")) {
        return true;
      }
      bool insideWord = false; // a drive is one letter: "it said:\n" names none
      for (; !text.empty(); text.remove_prefix(1)) {
        const bool letter = AsciiLetter(text[0]);
        if (text.size() >= 3 && letter && !insideWord && text[1] == ':' && (text[2] == '/' || text[2] == '\\')) {
          return true;
        }
        insideWord = letter;
        if (text.starts_with("${CMAKE_") || text.starts_with("${PROJECT_")) {
          const auto begin = text.find('_') + 1;
          const auto end = text.find('}', begin);
          if (end < text.size()) {
            const auto name = text.substr(begin, end - begin);
            if (name.ends_with("DIR") && std::ranges::all_of(name, IdentifierPart)) {
              return true;
            }
          }
        }
        if (
          text.size() >= 24 && text.starts_with("gh") && std::string_view("pousr").contains(text[2]) &&
          text[3] == '_' && std::ranges::all_of(text.substr(4, 20), IdentifierPart)
        ) {
          return true;
        }
      }
      return false;
    }
  } // namespace

  void JudgeMarks(
    const BuildFileFacts& file,
    const std::string_view rule,
    Faults& faults
  )
  {
    if (!IsCMake(file.name)) {
      return;
    }
    const auto& name = file.name;
    for (const Command& command : file.commands) {
      // ---- A command that a function stands for ----
      if (rule == "bare-command") {
        const auto& bare = file.bare;
        const auto found =
          bare.contains(command.name) ? bare.find(command.name) : bare.find(command.name + ":" + command.At(0));
        if (found != bare.end() && std::ranges::none_of(found->second, [&](const auto& function) {
          return name.starts_with(function.second);
        })) {
          std::string instead;
          for (const auto& function : found->second) {
            instead += (instead.empty() ? "" : " or ") + function.first;
          }
          faults.push_back(
            {"bare-command",
             name,
             command.line,
             found->first,
             command.name + "(" + command.At(0) + " ...) without its marks",
             "Call " + instead}
          );
        }
        continue;
      }
      // ---- The marks of a call ----
      const auto row = file.marks.find(command.name);
      if (row == file.marks.end()) {
        continue;
      }
      const Marks& marks = row->second;
      std::set<std::string> keys(marks.given.begin(), marks.given.end());
      keys.insert(marks.oneOf.begin(), marks.oneOf.end());
      keys.insert(marks.plain.begin(), marks.plain.end());
      const RowFields fields = FieldsOf(command, keys);
      const auto wrong =
        [&](const char* const rule, const std::string& key, const std::string& what, const std::string& next) {
        faults.push_back({rule, name, command.line, key, command.name + "(" + command.At(0) + " ...) " + what, next});
      };
      for (const std::string& given : marks.given) {
        if (rule == "mark-missing" && !fields.contains(given)) {
          wrong("mark-missing", given, "says no " + given, "Say it: " + given + " \"...\"");
        }
      }
      if (
        rule == "mark-missing" && !marks.oneOf.empty() &&
        std::ranges::none_of(marks.oneOf, [&](const std::string& one) {
        return fields.contains(one);
      })
      ) {
        wrong("mark-missing", marks.oneOf.front(), "says none of " + Joined(marks.oneOf), "Say one of them");
      }
      for (const auto& [key, words] : fields) {
        const std::string text = Joined(words);
        if (key.empty()) {
          continue;
        }
        if (
          rule == "mark-empty" &&
          (marks.plain.contains(key) ? words.empty() : !text.contains("${") && SaysNothing(text, command.At(0)))
        ) {
          wrong(
            "mark-empty",
            key,
            "has a " + key + " that says nothing: \"" + text + "\"",
            "Say what holds for this one alone, in some words"
          );
        }
        if (rule == "mark-private" && !marks.plain.contains(key) && PrivateMark(text)) {
          wrong(
            "mark-private",
            key,
            "has a path, a person or a key in " + key,
            "Name the thing, not its place on somebody's computer"
          );
        }
      }
    }
  }

  void JudgeContextMarks(
    const BuildFileContext& context,
    const std::string_view rule,
    Faults& faults
  )
  {
    JudgeMarks(context.file, rule, faults);
    auto embedded = context.file;
    embedded.commands = context.embeddedStarts;
    JudgeMarks(embedded, rule, faults);
  }

  void RuleUntested::Judge(
    const Facts& input,
    Faults& faults
  )
  {
    const auto& rows = input.rows;
    const auto typedRules = input.typedRules;
    constexpr auto project = "tests/launch/CMakeLists.txt";
    std::set<std::string> sources;
    if (const auto commands = input.tree.commands.find(project); commands != input.tree.commands.end()) {
      std::set<std::string> runners;
      for (const auto& command : commands->second) {
        if (command.name == "scfa_add_test_in_parts") {
          runners.insert(command.At(2));
        }
      }
      for (const auto& command : commands->second) {
        if (command.name == "add_executable" && runners.contains(command.At(0))) {
          for (const auto& word : command.words) {
            if (word.text.ends_with(".cpp")) {
              sources.insert(Resolve(input.tree, project, word.text));
            }
          }
        }
      }
    }
    std::map<std::string, std::set<bool>> tests;
    for (const auto& file : input.checks) {
      for (const auto& declared : file.ruleIds) {
        if (std::ranges::find(typedRules, declared.text) == typedRules.end()) {
          faults.push_back(
            {"rule-untested",
             std::string(file.path),
             declared.line,
             std::string(declared.text),
             "rule `" + std::string(declared.text) + "` is declared without a family registration",
             "Register the rule in its family"}
          );
        }
      }
      for (const auto& returned : file.earlyReturns) {
        faults.push_back(
          {"rule-untested",
           std::string(file.path),
           returned.line,
           "return",
           "a test returns before its planted fault",
           "Run the breach before returning"}
        );
      }
      if (file.ruleTests.empty() || !sources.contains(std::string(file.path))) {
        continue;
      }
      for (const RuleTest& test : file.ruleTests) {
        const std::string rule(test.rule);
        tests[rule].insert(test.breach);
        if (!rows.rules.contains(rule)) {
          faults.push_back(
            {"rule-untested",
             std::string(file.path),
             test.line,
             rule,
             "it tests `" + rule + "`, which is no rule",
             std::string("Name a row of ") + kRules}
          );
        }
      }
    }
    for (const auto id : typedRules) {
      if (!rows.rules.contains(std::string(id))) {
        faults.push_back(
          {"rule-untested",
           kRules,
           1,
           std::string(id),
           "it tests `" + std::string(id) + "`, which is no rule",
           std::string("Name a row of ") + kRules}
        );
      }
    }
    for (const auto& [name, rule] : rows.rules) {
      const auto wrong = [&, line = rule.line](const std::string& found, const std::string& next) {
        faults.push_back({"rule-untested", kRules, line, name, name + " " + found, next});
      };
      if (rule.home.empty() || rule.page.empty() || rule.reason.empty()) {
        wrong("does not say its HOME, PAGE and REASON", "Say all three");
      }
      if (std::ranges::find(typedRules, name) != typedRules.end()) {
        if (input.proof) {
          const auto proof = input.proof->find(name);
          if (
            proof == input.proof->end() || proof->second.clean == 0 || proof->second.refused == 0 ||
            proof->second.failed != 0
          ) {
            const auto failure = proof == input.proof->end() || proof->second.failed == 0
                                   ? std::string()
                                   : ": " + std::to_string(proof->second.failed) + " samples fail, the first " +
                                       proof->second.firstFailure;
            wrong(
              "has no complete passing proof" + failure,
              "Run the rule on its clean samples and refuse its planted faults. See "
              "docs/rules/a-fault-that-can-come-back-is-refused-by-a-check.md"
            );
          }
        }
        continue;
      }
      if (!tests[name].contains(false)) {
        wrong("has no test with a clean case", "Add KeepsRule(\"" + name + "\") to tests/launch");
      }
      if (!tests[name].contains(true)) {
        wrong("has no test with a planted fault", "Add RefusedBy(\"" + name + "\", ...) to tests/launch");
      }
    }
  }
} // namespace architecture_check
