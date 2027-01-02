// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "ResultClosure.h"

#include "FilesRead.h"

#include <algorithm>
#include <array>
#include <format>
#include <unordered_map>

namespace benchmark_report
{

  void CompareResults(
    const ProgramCommands& baseline,
    const ProgramCommands& candidate,
    const SideFolders& ofBaseline,
    const SideFolders& ofCandidate,
    SheetVerdict& verdict
  )
  {
    struct Result
    {
      const std::string* file = nullptr;
      std::vector<std::uint32_t> madeOf; ///< numbers of other results
      bool differs = false;
      bool ownDifference = false; ///< its command or a file that it read differs
      bool ofOneThatDiffers = false;
      bool inOneWithout = false; ///< something made of it differs and has no difference of its own
      bool hasWitness = false;   ///< something made of it has no difference of its own, and is equal
    };
    std::vector<Result> results;
    std::vector<std::array<const ProgramCommands::Command*, 2>> commands; ///< of each result, on both sides
    std::unordered_map<std::string_view, std::uint32_t> numbers;
    const auto& right = candidate.commands;
    for (std::size_t l = 0, r = 0; l < baseline.commands.size(); ++l) {
      const auto& command = baseline.commands[l];
      while (r < right.size() && right[r].output < command.output) {
        ++r;
      }
      if (command.beside || r == right.size() || right[r].output != command.output) {
        continue; // one that a side alone has is a difference of the sheet already, and explains what is made of it
      }
      const auto bytes = CompareBytes(command.output, ofBaseline, ofCandidate);
      if (bytes != Bytes::NotThere) { // else the name of a step that makes other files, or none
        numbers.emplace(command.output, std::uint32_t(results.size()));
        results.push_back({&command.output, {}, bytes != Bytes::Equal, verdict.unlike.contains(command.output)});
        commands.push_back({&command, &right[r]});
      }
      // Debug information, an import library, a second header: made of the same, so it has to be equal alike.
      std::vector<const std::string*> others;
      for (const auto* const side : {&command.others, &right[r].others}) {
        for (const auto& other : *side) {
          if (std::ranges::none_of(others, [&](const std::string* const known) {
            return *known == other;
          })) {
            others.push_back(&other);
          }
        }
      }
      for (const auto* const other : others) {
        const auto of = CompareBytes(*other, ofBaseline, ofCandidate);
        if (of == Bytes::NotThere) {
          continue;
        }
        numbers.emplace(*other, std::uint32_t(results.size()));
        results.push_back({other, {}, of != Bytes::Equal, verdict.unlike.contains(command.output)});
        commands.push_back({&command, &right[r]});
      }
    }
    for (std::uint32_t at = 0; at < results.size(); ++at) {
      const auto note = [&](const std::string_view path) {
        if (const auto made = numbers.find(OutputName(path)); made != numbers.end() && made->second != at) {
          results[at].madeOf.push_back(made->second);
        }
      };
      for (const bool ofCandidate : {false, true}) {
        const auto& command = *commands[at][ofCandidate];
        for (const auto& word : (ofCandidate ? candidate : baseline).lists[command.list]) {
          ForEachPathIn(word, note);
        }
        std::ranges::for_each(command.madeOf, note);
      }
    }
    for (auto& one : results) {
      for (const auto part : one.madeOf) {
        if (auto& of = results[part]; of.differs) {
          one.ofOneThatDiffers = true;
          of.inOneWithout |= one.differs && !one.ownDifference;
          of.hasWitness |= !one.differs && !one.ownDifference;
        }
      }
    }
    std::uint32_t unseen = 0;
    std::string names;
    std::ranges::for_each(results, [&](const Result& one) {
      ++verdict.results.made;
      verdict.results.differ += one.differs;
      if (!one.differs) {
        return;
      }
      if (one.ownDifference || one.ofOneThatDiffers) {
        verdict.differences.push_back({Difference::Kind::Result, true, *one.file, 1, *one.file, true});
        return;
      }
      const bool stops = !one.hasWitness || one.inOneWithout; // nothing is made of the program, so it has no witness
      verdict.differences.push_back(
        {Difference::Kind::Result,
         true,
         *one.file + (stops ? "" : ", which changes nothing that is made of it"),
         1,
         *one.file,
         false,
         !stops}
      );
      if (stops && ++unseen <= 5) {
        names += (names.empty() ? "" : ", ") + *one.file;
      }
    });
    if (unseen != 0) {
      verdict.refusals.push_back(
        std::format(
          "{} result{} differ{} although nothing in this sheet does: something that it does not see had a hand in {}{}",
          unseen,
          unseen == 1 ? "" : "s",
          unseen == 1 ? "s" : "",
          names,
          unseen > 5 ? " and others" : ""
        )
      );
    }
  }

} // namespace benchmark_report
