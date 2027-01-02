// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Compares every list of exceptions with what it was before a change.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code
#include "compare-exceptions-with-before.h"
#include "cmake-breach-identity.h"

#include "rules.h"
#include "../core/ban-on-going-round.h"
#include "../facts/names-before-a-move.h"
#include "../families/build/exception-for-new-code.h"
#include "../families/build/facts.h"
#include "../families/inputs/names/read-naming-settings.h"
#include "../families/build/no-way-round.h"
#include "../readers/historical-launch-allowances.h"
#include "../readers/unified-diff.h"

#include <algorithm>
#include <array>
#include <fstream>
#include <limits>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <tuple>

namespace architecture_check
{
  namespace
  {
    constexpr auto kLintAllowances = "cmake/launch/linters/not-clean.txt";

    std::string ReadNow(
      const std::filesystem::path& root,
      const std::string& file
    )
    {
      const auto path = root / std::filesystem::path(std::u8string(file.begin(), file.end()));
      if (!std::filesystem::is_regular_file(std::filesystem::symlink_status(path))) {
        throw std::runtime_error(file + " is missing, is renamed, or is not a regular file");
      }
      std::ifstream stream(path, std::ios::binary);
      if (!stream) {
        throw std::runtime_error(file + " cannot be read");
      }
      std::string text(std::istreambuf_iterator<char>(stream), {});
      std::erase(text, '\r');
      return text;
    }

    void AddAllowance(
      ExceptionAllowances& allowed,
      ExceptionKey key,
      ExceptionAllowed row
    )
    {
      const auto [there, first] = allowed.try_emplace(std::move(key), row);
      if (first) {
        return;
      }
      auto& most = there->second.most;
      if (!most || !row.most) {
        most.reset();
      } else if (*row.most < 0 || *most > std::numeric_limits<long>::max() - *row.most) {
        throw std::runtime_error(row.list + ": the allowance count cannot be represented");
      } else {
        *most += *row.most;
      }
    }

    void AddLines(
      const std::string& file,
      std::string_view text,
      ExceptionAllowances& allowed
    )
    {
      for (int line = 1; !text.empty(); ++line) {
        const auto end = text.find('\n');
        auto entry = text.substr(0, end);
        text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
        entry = entry.substr(0, entry.find('#'));
        const auto first = entry.find_first_not_of(" \t");
        if (first != std::string_view::npos) {
          entry = entry.substr(first, entry.find_last_not_of(" \t") - first + 1);
          AddAllowance(allowed, {file, std::string(entry), ""}, {1, file, line});
        }
      }
    }

    void AddLaunchAllowances(
      const LaunchAllowanceLists& lists,
      ExceptionAllowances& allowed,
      std::set<std::string>& rules
    )
    {
      for (const auto& [name, rows] : lists) {
        const auto rule = std::string(kLaunchAllowanceFile) + " " + name;
        rules.insert(rule);
        for (const auto& row : rows) {
          std::string operands;
          for (const auto& operand : row.operands) {
            AppendIdentityField(operands, operand);
          }
          AddAllowance(allowed, {rule, row.file, std::move(operands)}, {1, kLaunchAllowanceFile, row.line});
        }
      }
    }

    /** All that the lists in `texts` allow; `rules` gets the rules, and the lists that there are. */
    ExceptionAllowances ReadAllowances(
      const Texts& texts,
      std::set<std::string>& rules
    )
    {
      ExceptionAllowances allowed;
      const Rows rows = ReadRows(texts);
      for (const auto& [rule, row] : rows.rules) {
        rules.insert(rule);
      }
      for (const auto& row : rows.exceptions) {
        const auto add = [&](const std::string& file, const std::string& use, const std::optional<long> most) {
          const auto list = row.origin.empty() ? std::string(kExceptions) : row.origin;
          AddAllowance(allowed, {row.rule, file, use}, {most, list, row.line});
        };
        if (row.files.empty()) {
          add("the whole project", "", row.limit);
        }
        for (const auto& file : row.files) {
          if (row.uses.empty()) {
            add(file, "", 1);
          }
          for (const auto& [use, most] : row.uses) {
            add(file, use, most);
          }
        }
      }
      rules.insert(kLintAllowances);
      if (const auto lint = texts.find(kLintAllowances); lint != texts.end()) {
        AddLines(lint->first, lint->second, allowed);
      }
      return allowed;
    }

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

    /** The present path by the former one, in each spelling that a breach has for it. */
    struct PathsAfterMove
    {
      std::map<std::string, std::string> files;
      std::map<std::string, std::string> withoutEnding;
      std::map<std::string, std::string> inKeys; ///< without its ending, as PathInKey writes it
    };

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

    void CompareBreaches(
      const Tree& before,
      const Tree& now,
      const PathsAfterMove& moved,
      const std::set<std::string>& rulesBefore,
      const std::string& today,
      Faults& unmatched
    )
    {
      const auto old = Judge(before, today);
      auto current = Judge(now, today);
      const BuildInput beforeInput(before);
      const BuildInput nowInput(now);
      std::map<BreachIdentity, std::size_t> remaining;
      for (const auto& breach : old.excused) {
        ++remaining[IdentifyBreach(breach, beforeInput, moved)];
      }
      for (const auto& breach : old.faults) {
        if (!rulesBefore.contains(breach.rule)) {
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
  } // namespace

  int RefuseExceptionsForNewCode(
    const std::filesystem::path& root,
    const std::string& files,
    const std::string& diff,
    const std::string& today,
    std::ostream& out
  )
  {
    ExceptionHistory history;
    Tree now;
    std::istringstream listed(files);
    for (std::string file; std::getline(listed, file, '\0');) {
      if (listed.eof() || file.size() < 3 || file[1] != ' ') {
        throw std::runtime_error("the list of files is not that of git ls-files -t");
      }
      if (file[0] == '?') {
        history.change.young.insert(file.substr(2));
      }
      now.names.insert(file.substr(2));
    }

    Faults faults;
    const auto changes = ReadUnifiedDiff(diff);
    for (const std::string file : {kRules, kExceptions, kNamingDebt, kLintAllowances, kLaunchAllowanceFile}) {
      now.texts.emplace(file, ReadNow(root, file));
    }
    for (const std::string file : {kOwners, kMarks, kNamingSettings}) {
      if (now.names.contains(file)) {
        now.texts.emplace(file, ReadNow(root, file));
      }
    }
    Tree before = now;
    PathsAfterMove moved;
    std::set<std::string> changed = history.change.young;
    std::size_t sourceReads = 0;
    const auto readChanged = [&](const std::string& file) {
      if (!now.texts.contains(file) && IsRead(file)) {
        now.texts.emplace(file, ReadNow(root, file));
        ++sourceReads;
      }
    };
    for (const auto& file : changes) {
      if (!file.to.empty()) {
        changed.insert(file.to);
        readChanged(file.to);
      }
      if (file.from != file.to && !file.from.empty()) {
        now.names.erase(file.from);
        if (std::ranges::find(NoWayRound::guardedFiles, file.from) != NoWayRound::guardedFiles.end()) {
          faults.push_back(
            {"exception-for-new-code",
             file.from,
             1,
             "ban",
             "the guarded file is missing or renamed",
             "Restore the file at this path"}
          );
        }
      }
      before.names.erase(file.to);
      if (file.from.empty()) {
        history.change.young.insert(file.to);
      } else {
        before.names.insert(file.from);
        if (!file.to.empty() && file.from != file.to) {
          history.change.movedFrom[file.to] = file.from;
          moved.files[file.from] = file.to;
        }
        const auto current = now.texts.find(file.to);
        if (current != now.texts.end() || (file.to.empty() && IsRead(file.from))) {
          before.texts[file.from] = TextBefore(current == now.texts.end() ? "" : current->second, file);
          std::erase(before.texts[file.from], '\r');
        }
      }
    }
    for (const auto& file : history.change.young) {
      before.names.erase(file);
      before.texts.erase(file);
      readChanged(file);
    }
    if (!before.texts.contains(kLaunchAllowanceFile)) {
      for (const std::string file : {"tests/launch/EntryRules.cpp", "tests/launch/ScriptRules.cpp"}) {
        if (!before.texts.contains(file)) {
          readChanged(file);
          before.texts.emplace(file, now.texts.at(file));
        }
      }
    }
    std::set<std::string> rulesNow;
    history.now = ReadAllowances(now.texts, rulesNow);
    history.before = ReadAllowances(before.texts, history.rulesBefore);
    const auto listsNow = ReadLaunchAllowances(now.texts.at(kLaunchAllowanceFile));
    const auto listsBefore = HistoricalLaunchAllowances(before.texts);
    AddLaunchAllowances(listsNow, history.now, history.rulesBefore);
    AddLaunchAllowances(listsBefore, history.before, history.rulesBefore);
    for (const auto& [name, rows] : listsBefore) {
      if (!listsNow.contains(name)) {
        faults.push_back(
          {"exception-for-new-code",
           kLaunchAllowanceFile,
           1,
           name,
           "the declared allowance list " + name + " is missing or renamed",
           "Keep its declaration; an empty list needs no rows"}
        );
      }
    }
    history.change.pathsBefore = PathsBeforeMove(history.change, now.names);
    for (const auto& [to, from] : history.change.pathsBefore) {
      moved.withoutEnding.emplace(from, to);
      moved.inKeys.emplace(PathInKey(from), PathInKey(to));
    }
    if (!changes.empty() || !changed.empty()) {
      CompareBreaches(before, now, moved, history.rulesBefore, today, history.excused);
    }
    out << "Allowance history read " << sourceReads << " changed source files\n";
    ExceptionHistoryRules::Judge([&](auto) -> const auto& {
      return history;
    }, faults);
    for (const auto& fault : faults) {
      out << fault.file << ':' << fault.line << ": " << fault.rule << ": " << fault.found
          << "\n  What to do: " << fault.next << ".\n  " << std::string(kNoWayRound) << '\n';
    }
    return faults.empty() ? 0 : 1;
  }
} // namespace architecture_check
