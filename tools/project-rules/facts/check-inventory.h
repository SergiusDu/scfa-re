// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The inventory and rows of a build check.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "commands.h"
#include "../core/excused-findings.h"

#include <optional>
#include <functional>
#include <set>

namespace architecture_check
{

  struct RuleRow
  {
    std::string home;
    std::string page;
    std::string reason;
    int line = 0;
    std::string border;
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

  struct BuildException : Exception
  {
    std::string layer; ///< of a file that lies in none
  };

  struct DispatchRow
  {
    std::vector<std::string> calls;
    std::vector<std::string> eval;
  };

  /** What cmake/settings says to the rules. */
  struct Rows
  {
    std::map<std::string, RuleRow> rules;
    std::vector<std::string> layers; ///< from the bottom up
    std::map<std::string, Entry> entries;
    std::map<std::string, DispatchRow> dispatch;
    std::map<std::string, int> sources; ///< the folders for sources, with the line of the row
    std::vector<std::string> owners;    ///< the lines that .github/CODEOWNERS has to have
    std::map<std::string, Marks> marks;
    std::vector<BuildException> exceptions;
  };

  struct Verdict : Evaluation
  {
    std::set<std::string> targetOwners;
    std::map<std::string, RuleRow> rules;
    std::size_t exceptionRows = 0;
  };

} // namespace architecture_check
