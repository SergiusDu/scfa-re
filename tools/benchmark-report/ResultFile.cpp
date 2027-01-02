// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "ResultFile.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <format>
#include <ranges>
#include <set>

namespace benchmark_report
{
  namespace
  {

    std::vector<std::string_view> Fields(
      const std::string_view line
    )
    {
      std::vector<std::string_view> fields;
      for (const auto field : line | std::views::split('|')) {
        fields.emplace_back(field);
      }
      return fields;
    }

    // A time that was measured is a number above nothing; everything else gives 0.
    double Time(
      const std::string_view word
    )
    {
      const std::string text(word); // std::from_chars reads no double on macOS before 26
      char* end = nullptr;
      const double value = std::strtod(text.c_str(), &end);
      return end == text.c_str() + text.size() && std::isfinite(value) && value > 0.0 ? value : 0.0;
    }

  } // namespace

  ResultFile ReadResultFile(
    const std::string_view text
  )
  {
    ResultFile file;
    unsigned pairs = 0;
    std::set<std::string, std::less<>> once; // the kinds of lines, and the facts of a build, that stand once
    const auto fault = [&file](std::string what) {
      if (file.fault.empty()) {
        file.fault = std::move(what);
      }
    };
    for (const auto part : text | std::views::split('\n')) {
      std::string_view line(part);
      if (line.ends_with('\r')) {
        line.remove_suffix(1);
      }
      if (line.empty()) {
        continue;
      }
      const auto fields = Fields(line);
      const bool isFact = fields[0] == "BUILD" && fields.size() >= 4;
      if (
        fields[0] != "PAIR" &&
        !once.insert(isFact ? std::format("{}|{}|{}", fields[0], fields[1], fields[2]) : std::string(fields[0])).second
      ) {
        fault(std::format("\"{}\" says something a second time", line));
      }
      if (file.complete) {
        fault(std::format("\"{}\" stands behind the end", line));
      } else if (fields[0] == "QUESTION" && fields.size() >= 2) { // the name of a branch may have a bar
        file.question = line.substr(line.find('|') + 1);
      } else if (fields[0] == "WORK" && fields.size() == 2) {
        file.work = fields[1];
      } else if (fields[0] == "BUILD" && fields.size() >= 4) { // a value may have bars of its own
        file.builds.emplace_back(line);
      } else if (fields[0] == "MACHINE" && fields.size() == 3) {
        file.machine = std::format("{}, {}", fields[2], fields[1]);
      } else if (fields[0] == "MEASURED-ON" && fields.size() == 2) {
        file.measuredOn = fields[1];
      } else if (fields[0] == "PAIR" && fields.size() == 5 && (fields[2] == "baseline" || fields[2] == "candidate")) {
        const double baseline = Time(fields[3]);
        const double candidate = Time(fields[4]);
        if (baseline == 0.0 || candidate == 0.0) {
          fault(std::format("\"{}\" has no time for both builds", line));
          continue;
        }
        const double logRatio = std::log(candidate) - std::log(baseline);
        auto& of = file.parts[std::string(fields[1])];
        of.logRatios += logRatio;
        ++of.pairs;
        of.baselineFirst += fields[2] == "baseline";
        ++pairs;
      } else if (fields[0] == "END" && fields.size() == 2) {
        file.complete = true;
        if (fields[1] != std::to_string(pairs)) {
          fault(std::format("it says {} pairs and has {}", fields[1], pairs));
        }
      } else {
        fault(std::format("nobody knows the line \"{}\"", line));
      }
    }
    if (!file.complete) {
      fault("it has no end: the run was cut off");
    }
    if (pairs == 0) {
      fault("it has no pair");
    }
    if (file.question.empty() || file.work.empty() || file.machine.empty() || file.measuredOn.empty()) {
      fault("it does not say its question, its work and its machine");
    }
    std::array<std::string_view, 2> sheets;
    for (const bool candidate : {false, true}) {
      const std::string_view side = candidate ? "candidate" : "baseline";
      for (const auto what : FactsOfABuild) {
        const auto begin = std::format("BUILD|{}|{}|", side, what);
        const auto fact = std::ranges::find_if(file.builds, [&](const std::string& line) {
          return line.starts_with(begin) && line.size() > begin.size();
        });
        if (fact == file.builds.end()) {
          fault(std::format("it does not say the {} of the {}", what, side));
        } else if (what == "sheet") {
          sheets[candidate] = std::string_view(*fact).substr(begin.size());
        } else if (what == "program") {
          file.programs[candidate] = std::string_view(*fact).substr(begin.size());
        }
      }
    }
    if (sheets[0] != sheets[1]) {
      fault("the baseline and candidate name different sheets");
    }
    for (const auto& [name, part] : file.parts) {
      if (2 * part.baselineFirst != part.pairs) {
        fault(
          std::format(
            "in {} of {} pairs of {} the baseline came first, not in half", part.baselineFirst, part.pairs, name
          )
        );
      }
      if (part.pairs != file.parts.begin()->second.pairs) {
        fault(
          std::format(
            "{} has {} pairs and {} has {}",
            name,
            part.pairs,
            file.parts.begin()->first,
            file.parts.begin()->second.pairs
          )
        );
      }
    }
    if (!file.fault.empty()) {
      file.parts.clear();
    }
    return file;
  }

  bool OneProgramTwice(
    const ResultFile& file
  )
  {
    return !file.programs[0].empty() && file.programs[0] == file.programs[1];
  }

  std::string WhyNotTogether(
    const std::span<const ResultFile> files
  )
  {
    std::set<std::string_view> machines;
    for (const auto& file : files) {
      if (file.question != files[0].question || file.work != files[0].work || file.builds != files[0].builds) {
        return "they compare different things";
      }
      if (!std::ranges::equal(file.parts | std::views::keys, files[0].parts | std::views::keys)) {
        return "they have measured different parts";
      }
      if (!machines.insert(file.measuredOn).second) {
        return "two of them come from the same machine, which counts once";
      }
    }
    return {};
  }

} // namespace benchmark_report
