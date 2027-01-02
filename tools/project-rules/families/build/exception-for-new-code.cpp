// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Refuses an exception for code that is younger than the check.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code
#include "exception-for-new-code.h"

#include "../../facts/names-before-a-move.h"

namespace architecture_check
{
  namespace
  {
    constexpr auto kNext = "Take the exception out and give the code the form that the rule asks for. See "
                           "docs/rules/no-check-is-bypassed.md";

    using FormerNames = std::map<std::string, std::string>;

    /** The row that <key> had before its file, the one that it uses, or both were moved. A row that still stands is
     * none. */
    ExceptionAllowances::const_iterator FindBeforeMove(
      const ExceptionHistory& history,
      const FormerNames& formerFiles,
      const FormerNames& formerUses,
      const ExceptionKey& key
    )
    {
      const auto file = formerFiles.find(key.file);
      const auto use = formerUses.find(key.use);
      if (file == formerFiles.end() && use == formerUses.end()) {
        return history.before.end();
      }
      const ExceptionKey old{
        key.rule, file == formerFiles.end() ? key.file : file->second, use == formerUses.end() ? key.use : use->second
      };
      return history.now.contains(old) ? history.before.end() : history.before.find(old);
    }
  } // namespace

  void ExceptionForNewCode::Judge(
    const Facts& history,
    Faults& faults
  )
  {
    const auto refuse = [&](const ExceptionAllowed& row, const ExceptionKey& key, const std::string& what) {
      faults.push_back(
        {std::string(id),
         row.list,
         row.line,
         key.rule,
         what + ": " + key.rule + " for " + key.file + (key.use.empty() ? "" : " with " + key.use),
         kNext}
      );
    };
    // The rules on names write a path without its ending, the others write it whole.
    FormerNames formerFiles = history.change.pathsBefore;
    FormerNames formerUses;
    for (const auto& [to, from] : history.change.pathsBefore) {
      formerUses.emplace(PathInKey(to), PathInKey(from));
    }
    for (auto* const former : {&formerFiles, &formerUses}) {
      former->insert(history.change.movedFrom.begin(), history.change.movedFrom.end());
    }
    for (const auto& [key, row] : history.now) {
      auto old = history.before.find(key);
      if (old == history.before.end()) {
        old = FindBeforeMove(history, formerFiles, formerUses, key);
      }
      if (old != history.before.end()) {
        if (old->second.most && (!row.most || *row.most > *old->second.most)) {
          refuse(row, key, "the exception allows more than before the change");
        }
      } else if (history.rulesBefore.contains(key.rule)) {
        refuse(row, key, "a new exception from a rule that was there before the change");
      }
    }
    for (const auto& breach : history.excused) {
      faults.push_back(
        {std::string(id),
         breach.file,
         breach.line,
         breach.rule,
         "an exception from " + breach.rule +
           " for code that is younger than the check or has no matching older breach",
         kNext}
      );
    }
  }
} // namespace architecture_check
