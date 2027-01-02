// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Resolves command examples against the checkout's command and test declarations.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "example-commands.h"

#include <algorithm>

namespace architecture_check
{
  namespace
  {
    std::string TestNames(
      const DocumentTree& tree
    )
    {
      std::string tests;
      for (const auto& [name, commands] : tree.commands) {
        for (const auto& command : commands) {
          if (
            command.name == "scfa_test" || command.name == "scfa_test_again" || command.name == "scfa_test_cases" ||
            command.name == "scfa_test_script" || command.name == "scfa_test_cmake" ||
            command.name == "scfa_test_binary"
          ) {
            tests += command.At(0) + '\n';
          }
          for (std::size_t index = 0; index + 1 < command.words.size(); ++index) {
            if (command.At(index) == "NAME") {
              tests += command.At(index + 1) + '\n';
            }
          }
        }
      }
      return tests;
    }

    std::string_view Word(
      std::string_view& rest
    )
    {
      rest.remove_prefix(std::min(rest.find_first_not_of(' '), rest.size()));
      const auto word = rest.substr(0, rest.find(' '));
      rest.remove_prefix(word.size());
      return word;
    }

    std::string Missing(
      const DocumentTree& tree,
      std::string_view example,
      std::string_view tests
    )
    {
      if (!example.starts_with("scfa ")) {
        return {};
      }
      Word(example);
      auto command = Word(example);
      if (command == "help") {
        command = Word(example);
      }
      if (command.empty() || !std::ranges::all_of(command, [](char c) {
        return c >= 'a' && c <= 'z';
      })) {
        return {};
      }
      auto next = example;
      const auto part = Word(next);
      const auto folder = "cmake/launch/commands/" + std::string(command);
      if (command != "help" && !tree.paths.contains(folder + ".cmake")) {
        return std::string(command);
      }
      const bool namedPart = !part.empty() &&
        std::ranges::all_of(
          part,
          [](char c) {
        return (c >= 'a' && c <= 'z') || c == '-';
      }
        ) &&
        part.front() != '-';
      if (
        namedPart && command == "check" && part != "test" &&
        !tree.paths.contains("cmake/launch/checks/" + std::string(part) + ".cmake")
      ) {
        return "check " + std::string(part);
      }
      constexpr std::array<std::string_view, 6> builds{"all", "play", "dev", "debug", "races", "memory"};
      if (
        namedPart && command == "clean" && !std::ranges::contains(builds, part) &&
        !tree.paths.contains(folder + "/" + std::string(part) + ".cmake")
      ) {
        return "clean " + std::string(part);
      }
      const auto filter = example.find(" -R ");
      if (filter != std::string_view::npos) {
        auto rest = example.substr(filter + 4);
        auto name = Word(rest);
        name.remove_prefix(std::min(name.find_first_not_of("\"'^"), name.size()));
        const auto end = name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_");
        name = name.substr(0, end);
        if (!name.empty() && !tests.contains(name)) {
          return "test -R " + std::string(name);
        }
      }
      return {};
    }
  } // namespace

  void GuideCommand::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    const auto tests = TestNames(tree);
    for (const auto& file : tree.files) {
      for (const auto& code : file.code) {
        if (code.block) {
          continue;
        }
        if (const auto missing = Missing(tree, code.text, tests); !missing.empty()) {
          faults.push_back(
            {std::string(id),
             file.path,
             code.line,
             missing,
             "names `" + missing + "`, which is not there",
             "`scfa help` lists the commands, `scfa test dev -N` the tests"}
          );
        }
      }
    }
  }
} // namespace architecture_check
