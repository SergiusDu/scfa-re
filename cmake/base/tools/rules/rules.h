// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The rules of the build that a text shows: owners, layers, the form of a file, marks and exceptions. main.cpp beside
// it asks them of a checkout, tests/launch/BuildRules.cpp of copies with a planted fault.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
//
// GUARDED(checks): no rule here names a file of the project. What may break one is a row of
// cmake/settings/exceptions.cmake.
//   Why: a file that a rule passes by in silence is where the next fault comes in.
//   Guard: .github/scripts/pr-guards.js tells a maintainer about each change here and there.
//   To change it: https://github.com/Draiget/scfa-re/blob/master/docs/rules/a-change-to-a-check-needs-a-maintainer.md
#pragma once

#include "read.h"

#include <cstddef>
#include <filesystem>
#include <istream>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace rules
{
  /** The files that git knows, or would know with the next `git add`. */
  struct Tree
  {
    std::set<std::string> names; ///< of all files, by their path from the root
    std::set<std::string> links; ///< those of them that are links
    Texts texts;                 ///< of those that a rule reads (IsRead)
  };

  /** A place that breaks a rule. */
  struct Fault
  {
    std::string rule; ///< its name in cmake/settings/rules.cmake
    std::string file;
    int line = 1;
    std::string key; ///< what an exception names after USES: a path, a command, or the word for the kind of fault
    std::string found;
    std::string next; ///< what to do
  };
  using Faults = std::vector<Fault>;

  struct RuleRow
  {
    std::string home;
    std::string page;
    std::string reason;
    int line = 0;
  };

  /** What a function that makes something has to be told, and the commands that it stands for. */
  struct Marks
  {
    std::vector<std::string> given;
    std::vector<std::string> oneOf;
    std::set<std::string> plain; ///< the words behind which stands no sentence
    std::vector<std::string> standsFor;
    std::string liesIn;
  };

  struct Entry
  {
    std::string layer;
    std::string kind;
    int line = 0;
  };

  struct Exception
  {
    std::string rule;
    std::vector<std::string> files; ///< one that ends with `/` stands for its folder
    /** The keys, each with the number of faults that it allows; without a number any, but one at least. */
    std::map<std::string, std::optional<long>> uses;
    std::string layer; ///< of a file that lies in none
    std::string because;
    std::string ends;
    std::string until; ///< the last day, as 2026-12-31
    int line = 0;
  };

  /** What cmake/settings says to the rules. */
  struct Rows
  {
    std::map<std::string, RuleRow> rules;
    std::vector<std::string> layers; ///< from the bottom up
    std::map<std::string, Entry> entries;
    std::map<std::string, int> sources; ///< the folders for sources, with the line of the row
    std::vector<std::string> owners;    ///< the lines that .github/CODEOWNERS has to have
    std::map<std::string, Marks> marks;
    std::vector<Exception> exceptions;
  };

  struct Verdict
  {
    Faults faults;
    std::vector<std::string> told; ///< the rules that are off, with their last day
    std::size_t files = 0;         ///< that were looked at
  };

  /** Whether a rule reads the file `name`. */
  bool IsRead(const std::string& name);

  /** @param names one in a line, as `git ls-files` prints them. One that is not there was deleted, and git was not
   * told. */
  Tree ReadTree(const std::filesystem::path& root, std::istream& names);

  Rows ReadRows(const Texts& texts);

  /** @param today as 2026-12-31: a rule that is off comes back after its last day. */
  Verdict Judge(const Tree& tree, const std::string& today);

  /** The faults for people: rule, place, what was found, why it matters, what to do and the page. */
  std::string Tell(const Verdict& verdict, const Texts& texts);
} // namespace rules
