// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
//
// Exception matching, validation and accounting for an evaluation.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "evaluation.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <optional>
#include <set>

namespace architecture_check
{
  struct Exception
  {
    std::string rule;
    std::vector<std::string> files; ///< A trailing slash covers the directory.
    std::map<std::string, std::optional<long>> uses;
    std::string because;
    std::string ends;
    std::string until;
    int line = 0;
    std::optional<long> limit = {};
    std::string origin{};
  };

  struct ExceptionPolicy
  {
    const char* fault;
    const char* file;
    const char* catalog;
    std::set<std::string_view> forbidden;
    std::set<std::string_view> guarded;
    std::set<std::string_view> singlePerPath = {};
    std::set<std::pair<std::string_view, std::string_view>> singlePerKey = {};
  };

  inline bool Names(
    const std::string_view pattern,
    const std::string_view name
  )
  {
    return pattern.ends_with('/') ? name.starts_with(pattern) : name == pattern;
  }

  inline bool SaysNothing(
    std::string text,
    std::string name
  )
  {
    for (std::string* const each : {&text, &name}) {
      std::string plain;
      for (const unsigned char letter : *each) {
        if (std::isalnum(letter) != 0 || letter >= 0x80) {
          plain += static_cast<char>(std::tolower(letter));
        } else if (!plain.empty() && plain.back() != ' ') {
          plain += ' ';
        }
      }
      if (plain.ends_with(' ')) {
        plain.pop_back();
      }
      *each = plain;
    }
    return text == name || !text.contains(' ');
  }

  inline bool ExceptionDate(
    const std::string_view day
  )
  {
    const auto digit = [](const char c) {
      return c >= '0' && c <= '9';
    };
    if (
      day.size() != 10 || !day.starts_with("20") || day[4] != '-' || day[7] != '-' ||
      !std::ranges::all_of(day.substr(2, 2), digit) || !std::ranges::all_of(day.substr(5, 2), digit) ||
      !std::ranges::all_of(day.substr(8, 2), digit)
    ) {
      return false;
    }
    const auto two = [&](const std::size_t at) {
      return static_cast<unsigned>((day[at] - '0') * 10 + day[at + 1] - '0');
    };
    const auto year = static_cast<int>(100 * two(0) + two(2));
    return year > 0 && (std::chrono::year(year) / two(5) / two(8)).ok();
  }
  template <class Row>
  Faults ReviewExceptions(
    const std::vector<Row>& rows,
    const auto& catalog,
    const ExceptionPolicy& policy,
    const auto& valid,
    const std::string_view today,
    Evaluation& verdict
  )
  {
    Faults& faults = verdict.faults;
    Faults about;
    std::map<std::string_view, std::vector<std::size_t>, std::less<>> byRule;
    for (std::size_t at = 0; at < faults.size(); ++at) {
      byRule[faults[at].rule].push_back(at);
    }
    std::vector<bool> removed(faults.size());
    const auto suppress = [&](auto& candidates, const auto& fits) {
      return std::erase_if(candidates, [&](std::size_t at) {
        if (!fits(at)) {
          return false;
        }
        removed[at] = true;
        return true;
      });
    };
    constexpr long kStep = 100;
    std::vector<const Row*> exceptions;
    exceptions.reserve(rows.size());
    for (const bool whole : {true, false}) {
      for (const Row& row : rows) {
        if (row.files.empty() == whole) {
          exceptions.push_back(&row);
        }
      }
    }
    std::set<std::string> off;
    for (const Row* entry : exceptions) {
      const Row& row = *entry;
      auto& counts = verdict.exceptions[row.rule];
      ++counts.declared;
      const auto wrong = [&](const std::string& found, const std::string& next) {
        about.push_back({policy.fault, row.origin.empty() ? policy.file : row.origin, row.line, row.rule, found, next});
      };
      if (!catalog.contains(row.rule) || policy.forbidden.contains(row.rule)) {
        wrong("`" + row.rule + "` is no rule that may be broken", std::string("Name a row of ") + policy.catalog);
        continue;
      }
      if (SaysNothing(row.because, row.rule) || SaysNothing(row.ends, row.rule)) {
        wrong("a row that does not say BECAUSE and ENDS", "Say why it is so, and what ends it");
        continue;
      }
      if (!row.until.empty() && !ExceptionDate(row.until)) {
        wrong("its last day, " + row.until + ", is not a calendar date", "Write a real year, month and day");
        continue;
      }
      if (!row.until.empty() && row.until < today) {
        wrong("its last day, " + row.until + ", is over", "Cure the cause and take out the row");
        continue;
      }
      if (
        policy.guarded.contains(row.rule) && (row.files.empty() || std::ranges::any_of(row.files, [](const auto& file) {
        return file.ends_with('/');
      }))
      ) {
        wrong(row.rule + " cannot be turned off", "Cure the breach of the layer or owner");
        continue;
      }
      auto& candidates = byRule[row.rule];
      if (row.files.empty()) { // the whole rule, in haste
        const auto there = std::ssize(candidates);
        if (row.until.empty()) {
          wrong("a whole rule is off without a last day", "Say UNTIL <year>-<month>-<day>");
        } else if (!row.limit || *row.limit != there || there == 0) {
          wrong("a whole-rule row needs COUNT " + std::to_string(there), "Bound the row to the faults it has today");
        } else {
          counts.suppressed += suppress(candidates, [](std::size_t) {
            return true;
          });
          off.insert(row.rule);
          verdict.told.push_back(row.rule + " is off until " + row.until + ": " + row.because);
        }
        continue;
      }
      if (off.contains(row.rule)) {
        continue; // it has nothing to allow until the rule is back
      }
      if (!valid(row, wrong)) {
        continue;
      }
      for (const std::string& file : row.files) {
        if (row.uses.empty()) {
          const auto fits = [&](std::size_t at) {
            return Names(file, faults[at].file);
          };
          const auto there = std::ranges::count_if(candidates, fits);
          if (!policy.singlePerPath.contains(row.rule) || file.ends_with('/') || there > 1) {
            wrong(file + " needs an operand or count", "Write USES <operand>=<count>");
          } else if (there == 0) {
            wrong(file + " does not break " + row.rule + " any more", "Take it out of the row");
          } else {
            counts.suppressed += suppress(candidates, fits);
          }
          continue;
        }
        for (const auto& [key, most] : row.uses) {
          const bool single = policy.singlePerKey.contains({row.rule, key});
          if (single && (most || file.ends_with('/'))) {
            wrong(file + " needs one file and no count for " + key, "Name the file and the operand alone");
            continue;
          }
          const auto limit = single ? std::optional<long>{1} : most;
          if (!limit || *limit <= 0) {
            wrong(file + " needs an operand or count for " + key, "Write USES <operand>=<count>");
            continue;
          }
          const auto fits = [&](std::size_t at) {
            const auto& fault = faults[at];
            const auto& subject = fault.subject.empty() ? fault.file : fault.subject;
            return Names(file, subject) && std::string_view(fault.key).substr(0, fault.key.find('=')) == key;
          };
          long there = std::ranges::count_if(candidates, fits);
          const auto first = std::ranges::find_if(candidates, fits);
          if (first != candidates.end() && faults[*first].key.contains('=')) { // the fault has a size of its own
            const auto& keyWithSize = faults[*first].key;
            const long size = std::stol(keyWithSize.substr(keyWithSize.find('=') + 1));
            there = size <= *limit && size > *limit - kStep ? *limit : size;
          }
          if (first == candidates.end()) {
            wrong(file + " does not break " + row.rule + " with " + key + " any more", "Take it out of the row");
          } else if (there == *limit) {
            counts.suppressed += suppress(candidates, fits);
          } else if (there < *limit) {
            counts.suppressed += suppress(candidates, fits);
            wrong(
              file + " needs " + key + "=" + std::to_string(there) + " and has " + std::to_string(*limit),
              "Write the smaller number: the list only gets shorter"
            );
          } else {
            // Which of them is the new one nobody can say here, so one fault names all their lines.
            Fault all = faults[*first];
            std::string lines;
            for (const auto at : candidates) {
              if (fits(at)) {
                lines += (lines.empty() ? "" : ", ") + std::to_string(faults[at].line);
              }
            }
            all.found += ", and its row allows " + key + "=" + std::to_string(*limit) + " of " + std::to_string(there) +
              " (lines " + lines + ")";
            suppress(candidates, fits);
            about.push_back(all);
          }
        }
      }
    }
    std::size_t at = 0;
    std::erase_if(faults, [&](Fault& fault) {
      if (!removed[at++]) {
        return false;
      }
      verdict.excused.push_back(std::move(fault));
      return true;
    });
    return about;
  }

  template <class Row>
  void ApplyExceptions(
    const std::vector<Row>& rows,
    const auto& catalog,
    const ExceptionPolicy& policy,
    const auto& valid,
    const std::string_view today,
    Evaluation& verdict
  )
  {
    auto findings = ReviewExceptions(rows, catalog, policy, valid, today, verdict);
    verdict.faults.append_range(std::move(findings));
  }
} // namespace architecture_check
