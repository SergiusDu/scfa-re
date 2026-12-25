// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// What is made says what it is for, by the function that asks for it; and each rule has its test.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "inside.h"

#include <algorithm>
#include <iterator>

namespace rules
{
  void MarksOf(
    const Tree& tree,
    const Rows& rows,
    Faults& faults
  )
  {
    static const std::regex own(
      R"(/Users/|/home/|[A-Za-z]:[/\\]|\$ENV\{|\$\{(CMAKE|PROJECT)_\w*DIR\}|gh[pousr]_\w{20})"
    );
    std::map<std::string, std::vector<std::pair<std::string, std::string>>> bare; // command -> function, its folder
    for (const auto& [function, marks] : rows.marks) {
      for (const std::string& command : marks.standsFor) {
        bare[command].emplace_back(function, marks.liesIn);
      }
    }
    ForEachCMake(tree, [&](const std::string& name, const Commands& commands) {
      for (const Command& command : commands) {
        // ---- A command that a function stands for ----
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
        // ---- The marks of a call ----
        const auto row = rows.marks.find(command.name);
        if (row == rows.marks.end()) {
          continue;
        }
        const Marks& marks = row->second;
        std::set<std::string> keys(marks.given.begin(), marks.given.end());
        keys.insert(marks.oneOf.begin(), marks.oneOf.end());
        keys.insert(marks.plain.begin(), marks.plain.end());
        const Fields fields = FieldsOf(command, keys);
        const auto wrong =
          [&](const char* const rule, const std::string& key, const std::string& what, const std::string& next) {
          faults.push_back({rule, name, command.line, key, command.name + "(" + command.At(0) + " ...) " + what, next});
        };
        for (const std::string& given : marks.given) {
          if (!fields.contains(given)) {
            wrong("mark-missing", given, "says no " + given, "Say it: " + given + " \"...\"");
          }
        }
        if (!marks.oneOf.empty() && std::ranges::none_of(marks.oneOf, [&](const std::string& one) {
          return fields.contains(one);
        })) {
          wrong("mark-missing", marks.oneOf.front(), "says none of " + Joined(marks.oneOf), "Say one of them");
        }
        for (const auto& [key, words] : fields) {
          const std::string text = Joined(words);
          if (key.empty()) {
            continue;
          }
          if (marks.plain.contains(key) ? words.empty() : !text.contains("${") && SaysNothing(text, command.At(0))) {
            wrong(
              "mark-empty",
              key,
              "has a " + key + " that says nothing: \"" + text + "\"",
              "Say what holds for this one alone, in some words"
            );
          }
          if (!marks.plain.contains(key) && std::regex_search(text, own)) {
            wrong(
              "mark-private",
              key,
              "has a path, a person or a key in " + key,
              "Name the thing, not its place on somebody's computer"
            );
          }
        }
      }
    });
  }

  void Tests(
    const Tree& tree,
    const Rows& rows,
    Faults& faults
  )
  {
    std::map<std::string, std::set<std::string>> tests;
    for (const auto& [name, text] : tree.texts) {
      if (!IsTest(name)) {
        continue;
      }
      for (const std::string call : {"KeepsRule", "RefusedBy"}) {
        for (std::size_t at = text.find(call); at != std::string::npos; at = text.find(call, at + 1)) {
          // KeepsRule("form-name" ...), where the name can stand in a line of its own.
          const std::size_t open = at + call.size();
          const std::size_t quote = text.find_first_not_of(" \n", open + 1);
          if (open >= text.size() || text[open] != '(' || quote == std::string::npos || text[quote] != '"') {
            continue;
          }
          const std::string rule = text.substr(quote + 1, text.find('"', quote + 1) - quote - 1);
          tests[rule].insert(call);
          if (!rows.rules.contains(rule)) {
            faults.push_back(
              {"rule-untested",
               name,
               LineAt(text, at),
               rule,
               "it tests `" + rule + "`, which is no rule",
               std::string("Name a row of ") + kRules}
            );
          }
        }
      }
    }
    for (const auto& [name, rule] : rows.rules) {
      const auto wrong = [&, line = rule.line](const std::string& found, const std::string& next) {
        faults.push_back({"rule-untested", kRules, line, name, name + " " + found, next});
      };
      if (rule.home.empty() || rule.page.empty() || rule.reason.empty()) {
        wrong("does not say its HOME, PAGE and REASON", "Say all three");
      }
      if (!tests[name].contains("KeepsRule")) {
        wrong("has no test with a clean case", "Add KeepsRule(\"" + name + "\") to tests/launch");
      }
      if (!tests[name].contains("RefusedBy")) {
        wrong("has no test with a planted fault", "Add RefusedBy(\"" + name + "\", ...) to tests/launch");
      }
    }
  }
} // namespace rules
