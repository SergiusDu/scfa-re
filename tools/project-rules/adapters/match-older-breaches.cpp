// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Judges the tree before a change and that of today by the same rules, and matches their breaches one to one.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code
#include "match-older-breaches.h"
#include "cmake-breach-identity.h"

#include "ask-the-rules.h"
#include "../families/build/facts.h"
#include "../families/inputs/names/read-naming-settings.h"

#include <algorithm>
#include <optional>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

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

    /** What is missing from a file, and a file's name, have no words of their own. */
    bool HasWords(
      const Fault& breach
    )
    {
      return !NamesTwoPaths(breach) && breach.rule != "name-empty-word" && breach.rule != "form-name" &&
        breach.rule != "form-length" && breach.rule != "form-head" &&
        (breach.rule != "form-kind" || breach.key != "guard"); // a missing include_guard
    }

    /** Hands `write` each command of a CMake file that stands on the line of the breach. */
    void ForCommandsOnLine(
      const Fault& breach,
      const BuildInput& input,
      const std::string_view text,
      const auto& write
    )
    {
      for (const auto& command : CommandsIn(input, breach.file)) {
        if (command.line > breach.line) {
          break;
        }
        const auto commandText = text.substr(command.begin, command.end - command.begin);
        if (command.line + std::ranges::count(commandText, '\n') >= breach.line) {
          write(command);
        }
      }
    }

    std::string LineOf(
      const Fault& breach,
      std::string_view line
    )
    {
      for (int at = 1; at < breach.line && !line.empty(); ++at) {
        const auto end = line.find('\n');
        line.remove_prefix(end == std::string_view::npos ? line.size() : end + 1);
      }
      line = line.substr(0, line.find('\n'));
      const auto first = line.find_first_not_of(" \t");
      if (first == std::string_view::npos) {
        return {};
      }
      return std::string(line.substr(first, line.find_last_not_of(" \t") - first + 1));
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
      if (!HasWords(breach)) {
        return "whole file";
      }
      const auto source = input.texts.find(breach.file);
      if (source == input.texts.end()) {
        return {};
      }
      std::string record;
      if (IsCMake(breach.file)) {
        ForCommandsOnLine(breach, input, source->second, [&](const Command& command) {
          AppendCMakeBreachIdentity(record, command, breach);
          record += '\n';
        });
      }
      return record.empty() ? LineOf(breach, source->second) : record;
    }

    /** Rule, key, subject and words of a breach. */
    using BreachWords = std::tuple<std::string, std::string, std::string, std::string>;

    /**
     * By these a breach of a CMake file is known again in another file: every word of its commands, and the function in
     * which they stand, because short commands are written alike in many places. Nothing for a line of C++, whose
     * function is not read, and for a breach of a whole file, which is told at line 1.
     */
    std::optional<BreachWords> FindBreachWords(
      const Fault& breach,
      const BuildInput& input
    )
    {
      const auto source = input.texts.find(breach.file);
      if (!IsCMake(breach.file) || !HasWords(breach) || breach.line == 1 || source == input.texts.end()) {
        return std::nullopt;
      }
      std::string words;
      ForCommandsOnLine(breach, input, source->second, [&](const Command& command) {
        AppendIdentityField(words, command.function);
        AppendIdentityField(words, command.name);
        for (const auto& word : command.words) {
          AppendIdentityField(words, word.quoted ? "quoted" : "unquoted");
          AppendIdentityField(words, word.text);
        }
        words += '\n';
      });
      if (words.empty()) {
        return std::nullopt;
      }
      return BreachWords{
        breach.rule, breach.key, breach.subject == breach.file ? "" : breach.subject, std::move(words)
      };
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
     * A tree without rules.cmake, marks.cmake, owners.cmake or specific-names.cmake is judged by those of today, else
     * nothing in it is a breach.
     */
    void LendMissingDeclarations(
      const Tree& now,
      Tree& before
    )
    {
      for (const std::string file : {kRules, kMarks, kOwners, kNamingSettings}) {
        const auto declaration = now.texts.find(file);
        if (!before.names.contains(file) && declaration != now.texts.end()) {
          before.texts.try_emplace(file, declaration->second);
        }
      }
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
    LendMissingDeclarations(now, before);
    const auto old = Judge(before, today);
    auto current = Judge(now, today);
    const BuildInput beforeInput(before);
    const BuildInput nowInput(now);
    std::map<BreachIdentity, std::vector<const Fault*>> remaining;
    const auto remember = [&](const Fault& breach) {
      // A declaration that was lent, or a list put at its present path, is no file of that tree.
      if (before.names.contains(breach.file) || !before.texts.contains(breach.file)) {
        remaining[IdentifyBreach(breach, beforeInput, moved)].push_back(&breach);
      }
    };
    std::ranges::for_each(old.excused, remember);
    for (const auto& breach : old.faults) {
      if (!rulesBefore.contains(breach.rule)) {
        remember(breach);
      }
    }
    Faults unmatchedInFile;
    for (auto& breach : current.excused) {
      const auto identity = IdentifyBreach(breach, nowInput, {});
      const auto match = remaining.find(identity);
      if (std::get<4>(identity).empty() || match == remaining.end()) {
        unmatchedInFile.push_back(std::move(breach));
      } else if (match->second.pop_back(); match->second.empty()) {
        remaining.erase(match);
      }
    }
    // What no file keeps can stand in another one now. Each older breach excuses one, so a second copy stays unmatched.
    std::map<BreachWords, std::size_t> gone;
    for (const auto& [identity, breaches] : remaining) {
      for (const auto* const breach : breaches) {
        if (auto words = FindBreachWords(*breach, beforeInput)) {
          ++gone[std::move(*words)];
        }
      }
    }
    for (auto& breach : unmatchedInFile) {
      const auto words = FindBreachWords(breach, nowInput);
      const auto match = words ? gone.find(*words) : gone.end();
      if (match == gone.end()) {
        unmatched.push_back(std::move(breach));
      } else if (--match->second == 0) {
        gone.erase(match);
      }
    }
  }
} // namespace architecture_check
