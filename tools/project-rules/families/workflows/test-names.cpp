// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Holds the names that ctest is started with against those that the build registers.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "test-names.h"

#include <ranges>

namespace architecture_check
{
  namespace
  {
    struct RegisteredTests
    {
      std::set<std::string, std::less<>> names;
      std::set<std::string, std::less<>> inParts; ///< `online` stands for online_1 and on

      explicit RegisteredTests(
        const std::map<std::string, Commands>& files
      )
      {
        for (const auto& command : files | std::views::values | std::views::join) {
          if (command.name == "add_test" && command.At(0) == "NAME") {
            names.insert(command.At(1));
          } else if (
            command.name == "scfa_add_test_in_parts" ||
            (command.name == "scfa_test" && std::ranges::contains(command.words, "PARTS", &Word::text))
          ) {
            inParts.insert(command.At(0));
          } else if (
            command.name == "scfa_test" || command.name == "scfa_test_again" || command.name == "scfa_test_cases" ||
            command.name == "scfa_test_script" || command.name == "scfa_test_cmake" || command.name == "scfa_test_binary"
          ) {
            names.insert(command.At(0));
          }
        }
      }

      bool HasOneOf(
        std::string_view name,
        bool wholeName
      ) const
      {
        if (wholeName) {
          const auto end = name.rfind('_');
          const auto number = end == name.npos ? std::string_view{} : name.substr(end + 1);
          return names.contains(name) ||
            (!number.empty() && std::ranges::all_of(number, AsciiDigit) && inParts.contains(name.substr(0, end)));
        }
        const auto starts = [&](const std::string& test) {
          return test.starts_with(name);
        };
        return std::ranges::any_of(names, starts) || std::ranges::any_of(inParts, [&](const std::string& test) {
          return starts(test + "_") || name.starts_with(test + "_");
        });
      }
    };

    void Judge(
      const Command& command,
      const RegisteredTests& tests,
      const auto& tell
    )
    {
      if (!std::ranges::contains(command.words, "--no-tests=error", &Word::text)) {
        tell("ctest without --no-tests=error", "Add it: no test is no success");
      }
      for (std::size_t at = 1; at + 1 < command.words.size(); ++at) {
        if (command.At(at) != "-R" && command.At(at) != "--tests-regex") {
          continue;
        }
        const auto selection = command.At(at + 1);
        for (const auto part : std::views::split(selection, '|')) {
          const std::string_view pattern(part);
          const bool wholeName = pattern.ends_with('$');
          const auto name = pattern.starts_with('^') ? pattern.substr(1, pattern.size() - (wholeName ? 2 : 1)) : "";
          if (name.empty() || !std::ranges::all_of(name, [](const char c) {
            return IdentifierPart(c) || c == '-';
          })) {
            tell(
              "`" + std::string(pattern) + "` is no list of names, so nobody sees what it selects",
              "Write `^name$`, or `^start`"
            );
          } else if (!tests.HasOneOf(name, wholeName)) {
            tell("no file registers a test for `" + std::string(pattern) + "`", "Write its row in cmake/tests");
          }
        }
      }
    }
  } // namespace

  void WorkflowTestNames::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    const RegisteredTests registered(tree.cmake);
    constexpr std::string_view checks = "cmake/launch/checks";
    bool found = false;
    for (const auto& [file, commands] : tree.cmake) {
      if (!file.starts_with(std::string(checks) + "/")) {
        continue;
      }
      for (const auto& command : commands) {
        if (command.At(0) != "ctest") {
          continue;
        }
        found = true;
        architecture_check::Judge(command, registered, [&](std::string text, const char* next) {
          faults.push_back({std::string(id), file, command.line, {}, std::move(text), next});
        });
      }
    }
    if (!found) {
      faults.push_back(
        {std::string(id),
         std::string(checks),
         1,
         {},
         "no line of ctest is left, or this rule no longer sees it",
         "Mend it"}
      );
    }
  }
} // namespace architecture_check
