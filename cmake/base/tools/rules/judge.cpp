// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Asks all rules, takes out what a row allows, and names the rows that nothing needs.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "inside.h"

#include <algorithm>

namespace rules
{
  namespace
  {
    constexpr const char* kPages = "https://github.com/Draiget/scfa-re/blob/master/docs/development/build/";
    /** A limit for the lines of a long file is rounded up to this, so that not every edit changes its row. */
    constexpr long kStep = 100;

    /** Takes out of `faults` what a row allows, and adds the rows that nothing needs. */
    void Except(
      const Rows& rows,
      const std::string& today,
      Verdict& verdict
    )
    {
      Faults& faults = verdict.faults;
      Faults about;
      static const std::regex day("20[0-9]{2}-[01][0-9]-[0-3][0-9]");
      static const std::set<std::string> always{"exception-needless", "rule-untested"};
      std::vector<Exception> exceptions = rows.exceptions;
      std::ranges::stable_partition(exceptions, [](const Exception& row) {
        return row.files.empty(); // the rules that are off come first
      });
      std::set<std::string> off;
      for (const Exception& row : exceptions) {
        const auto wrong = [&](const std::string& found, const std::string& next) {
          about.push_back({"exception-needless", kExceptions, row.line, row.rule, found, next});
        };
        if (!rows.rules.contains(row.rule) || always.contains(row.rule)) {
          wrong("`" + row.rule + "` is no rule that may be broken", std::string("Name a row of ") + kRules);
          continue;
        }
        if (SaysNothing(row.because, row.rule) || SaysNothing(row.ends, row.rule)) {
          wrong("a row that does not say BECAUSE and ENDS", "Say why it is so, and what ends it");
          continue;
        }
        if (!row.until.empty() && (!std::regex_match(row.until, day) || row.until < today)) {
          wrong("its last day, " + row.until + ", is over", "Cure the cause and take out the row");
          continue;
        }
        if (row.files.empty()) { // the whole rule, in haste
          if (row.until.empty()) {
            wrong("a whole rule is off without a last day", "Say UNTIL <year>-<month>-<day>");
          } else {
            std::erase_if(faults, [&](const Fault& fault) {
              return fault.rule == row.rule;
            });
            off.insert(row.rule);
            verdict.told.push_back(row.rule + " is off until " + row.until + ": " + row.because);
          }
          continue;
        }
        if (off.contains(row.rule)) {
          continue; // it has nothing to allow until the rule is back
        }
        if (row.rule == "file-owner" && std::ranges::find(rows.layers, row.layer) == rows.layers.end()) {
          wrong("no LAYER answers for these files", "Name one of the rows scfa_layer");
          continue;
        }
        for (const std::string& file : row.files) {
          if (row.uses.empty()) {
            if (std::erase_if(faults, [&](const Fault& fault) {
              return fault.rule == row.rule && Names(file, fault.file);
            }) == 0) {
              wrong(file + " does not break " + row.rule + " any more", "Take it out of the row");
            }
            continue;
          }
          for (const auto& [key, most] : row.uses) {
            const auto fits = [&](const Fault& fault) {
              return fault.rule == row.rule && Names(file, fault.file) &&
                fault.key.substr(0, fault.key.find('=')) == key;
            };
            long there = std::ranges::count_if(faults, fits);
            const auto first = std::ranges::find_if(faults, fits);
            if (first != faults.end() && first->key.contains('=')) { // the fault has a size of its own
              const long size = std::stol(first->key.substr(first->key.find('=') + 1));
              there = most && size <= *most && size > *most - kStep ? *most : size;
            }
            if (first == faults.end()) {
              wrong(file + " does not break " + row.rule + " with " + key + " any more", "Take it out of the row");
            } else if (!most || there == *most) {
              std::erase_if(faults, fits);
            } else if (there < *most) {
              std::erase_if(faults, fits);
              wrong(
                file + " needs " + key + "=" + std::to_string(there) + " and has " + std::to_string(*most),
                "Write the smaller number: the list only gets shorter"
              );
            } else {
              // Which of them is the new one nobody can say here, so one fault names all their lines.
              Fault all = *first;
              std::string lines;
              for (const Fault& fault : faults) {
                if (fits(fault)) {
                  lines += (lines.empty() ? "" : ", ") + std::to_string(fault.line);
                }
              }
              all.found += ", and its row allows " + key + "=" + std::to_string(*most) + " of " +
                std::to_string(there) + " (lines " + lines + ")";
              std::erase_if(faults, fits);
              about.push_back(all);
            }
          }
        }
      }
      faults.insert(faults.end(), about.begin(), about.end());
    }
  } // namespace

  Verdict Judge(
    const Tree& tree,
    const std::string& today
  )
  {
    const Rows rows = ReadRows(tree.texts);
    Verdict verdict;
    verdict.files = static_cast<std::size_t>(std::ranges::count_if(tree.names, IsBuildFile));
    // A check that saw nothing has checked nothing.
    if (rows.rules.empty() || rows.layers.empty() || rows.marks.empty() || verdict.files < rows.entries.size()) {
      verdict.faults.push_back(
        {"file-owner",
         kRules,
         1,
         "nothing",
         "no rows or no files were given, so nothing was looked at",
         "Start it with `scfa test dev scripts` in a checkout"}
      );
      return verdict;
    }
    Owners(tree, rows, verdict.faults);
    Sources(tree, rows, verdict.faults);
    Uses(tree, rows, verdict.faults);
    Least(tree, verdict.faults);
    Ways(tree, verdict.faults);
    Forms(tree, rows, verdict.faults);
    MarksOf(tree, rows, verdict.faults);
    Ends(tree, verdict.faults);
    Tests(tree, rows, verdict.faults);
    Except(rows, today, verdict);
    return verdict;
  }

  std::string Tell(
    const Verdict& verdict,
    const Texts& texts
  )
  {
    const Rows rows = ReadRows(texts);
    std::string text;
    for (const Fault& fault : verdict.faults) {
      const auto row = rows.rules.find(fault.rule);
      text += fault.file + ":" + std::to_string(fault.line) + ": " + fault.rule + ": " + fault.found + "\n";
      if (row != rows.rules.end()) {
        text += "  Why it matters: " + row->second.reason + ".\n";
      }
      text += "  What to do: " + fault.next + ".\n";
      if (row != rows.rules.end()) {
        text += "  " + std::string(kPages) + row->second.page + "\n";
      }
    }
    for (const std::string& off : verdict.told) {
      text += "A rule is off: " + off + "\n";
    }
    return text + std::to_string(verdict.files) + " files of the build, " + std::to_string(rows.rules.size()) +
      " rules, " + std::to_string(rows.exceptions.size()) + " exceptions: " + std::to_string(verdict.faults.size()) +
      " faults\n";
  }
} // namespace rules
