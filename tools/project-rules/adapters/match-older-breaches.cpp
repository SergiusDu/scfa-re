// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Judges the tree before a change and that of today by the same rules, and matches their breaches one to one.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code
#include "match-older-breaches.h"
#include "cmake-breach-identity.h"

#include "rules.h"
#include "../families/build/facts.h"

#include <algorithm>
#include <string_view>
#include <tuple>
#include <utility>

namespace architecture_check
{
  namespace
  {
    /** Its subject and its key are paths without their ending; its file is only the first one of the subject. */
    bool NamesTwoPaths(
      const Fault& breach
    )
    {
      return breach.rule == "name-duplicate" || breach.rule == "name-neighbour-prefix";
    }

    std::string BreachSource(
      const Fault& breach,
      const BuildInput& input
    )
    {
      if (breach.rule == "form-name") {
        return breach.file.substr(breach.file.rfind('/') + 1);
      }
      if (NamesTwoPaths(breach) || breach.rule == "name-empty-word") {
        return "path identity";
      }
      if (
        breach.rule == "form-length" || breach.rule == "form-head" ||
        (breach.rule == "form-kind" && breach.key == "guard") // a missing include_guard has no text of its own
      ) {
        return "whole file";
      }
      const auto source = input.texts.find(breach.file);
      if (source == input.texts.end()) {
        return {};
      }
      const auto& text = source->second;
      std::string record;
      if (IsCMake(breach.file)) {
        for (const auto& command : CommandsIn(input, breach.file)) {
          if (command.line > breach.line) {
            break;
          }
          const auto commandText = std::string_view(text).substr(command.begin, command.end - command.begin);
          if (command.line + std::ranges::count(commandText, '\n') < breach.line) {
            continue;
          }
          AppendCMakeBreachIdentity(record, command, breach);
          record += '\n';
        }
      }
      if (record.empty()) {
        std::string_view line = text;
        for (int at = 1; at < breach.line && !line.empty(); ++at) {
          const auto end = line.find('\n');
          line.remove_prefix(end == std::string_view::npos ? line.size() : end + 1);
        }
        line = line.substr(0, line.find('\n'));
        const auto first = line.find_first_not_of(" \t");
        if (first != std::string_view::npos) {
          record = line.substr(first, line.find_last_not_of(" \t") - first + 1);
        }
      }
      return record;
    }

    using BreachIdentity = std::tuple<std::string, std::string, std::string, std::string, std::string>;

    BreachIdentity IdentifyBreach(
      const Fault& breach,
      const BuildInput& source,
      const PathsAfterMove& moved
    )
    {
      const auto after = [](const std::map<std::string, std::string>& paths, const std::string& path) {
        const auto place = paths.find(path);
        return place == paths.end() ? path : place->second;
      };
      if (NamesTwoPaths(breach)) {
        const auto subject = after(moved.withoutEnding, breach.subject);
        return {subject, breach.rule, after(moved.inKeys, breach.key), subject, BreachSource(breach, source)};
      }
      const auto key = breach.rule == "form-length" ? "lines" : breach.key;
      return {
        after(moved.files, breach.file),
        breach.rule,
        key,
        after(moved.files, breach.subject),
        BreachSource(breach, source)
      };
    }

    /**
     * A tree that is older than rules.cmake, marks.cmake or owners.cmake is judged by those of today, else nothing in
     * it is a breach. They are no files of that tree: `names` stays without them, and CompareBreaches leaves out their
     * own breaches.
     */
    std::set<std::string> LendMissingDeclarations(
      const Tree& now,
      Tree& before
    )
    {
      std::set<std::string> lent;
      for (const std::string file : {kRules, kMarks, kOwners}) {
        const auto declaration = now.texts.find(file);
        if (!before.names.contains(file) && declaration != now.texts.end()) {
          before.texts.insert_or_assign(file, declaration->second);
          lent.insert(file);
        }
      }
      return lent;
    }
  } // namespace

  void CompareBreaches(
    Tree before,
    const Tree& now,
    const PathsAfterMove& moved,
    const std::set<std::string>& rulesBefore,
    const std::string& today,
    Faults& unmatched
  )
  {
    const auto lent = LendMissingDeclarations(now, before);
    const auto old = Judge(before, today);
    auto current = Judge(now, today);
    const BuildInput beforeInput(before);
    const BuildInput nowInput(now);
    std::map<BreachIdentity, std::size_t> remaining;
    for (const auto& breach : old.excused) {
      if (!lent.contains(breach.file)) {
        ++remaining[IdentifyBreach(breach, beforeInput, moved)];
      }
    }
    for (const auto& breach : old.faults) {
      if (!lent.contains(breach.file) && !rulesBefore.contains(breach.rule)) {
        ++remaining[IdentifyBreach(breach, beforeInput, moved)];
      }
    }
    for (auto& breach : current.excused) {
      auto identity = IdentifyBreach(breach, nowInput, {});
      const auto match = remaining.find(identity);
      if (std::get<4>(identity).empty() || match == remaining.end()) {
        unmatched.push_back(std::move(breach));
      } else if (--match->second == 0) {
        remaining.erase(match);
      }
    }
  }
} // namespace architecture_check
