// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>
#include <map>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace benchmark_report
{

  /// What one machine measured, as `scfa benchmark` writes it. One line is one fact, its fields between bars:
  /// ```
  /// QUESTION|<row, or commit>
  /// WORK|<library, or the number of a recorded game>
  /// BUILD|<baseline, candidate or both>|<what>|<value>
  /// MACHINE|<system>|<processor>
  /// MEASURED-ON|<digest of the name of the one machine>
  /// PAIR|<part>|<which came first>|<time of the baseline>|<time of the candidate>
  /// END|<number of pairs>
  /// ```
  struct ResultFile
  {
    /// The pairs of one part, summed: only their mean and the order count afterwards.
    struct Part
    {
      double logRatios = 0.0;
      unsigned pairs = 0;
      unsigned baselineFirst = 0; ///< of `pairs`: half of them, so that being second helps both alike
    };

    std::string question;
    std::string work;
    std::string machine;
    std::string measuredOn;          ///< one machine measured twice is one machine
    std::vector<std::string> builds; ///< the lines BUILD, in the order of the file
    std::array<std::string, 2> programs;
    std::map<std::string, Part> parts;
    bool complete = false;
    std::string fault; ///< why nothing of it counts; empty for a good file
  };

  /// What has to be known of each build. A file without one of them does not count.
  inline constexpr std::string_view FactsOfABuild[] = {"commit", "program", "sheet"};

  /// Why <files> give no answer together: another question, other builds, other parts, or one machine twice. Empty when
  /// they do.
  [[nodiscard]] std::string WhyNotTogether(std::span<const ResultFile> files);

  /// Whether both builds of <file> are the same program, byte for byte, as the control has them.
  [[nodiscard]] bool OneProgramTwice(const ResultFile& file);

  /// Reads the text of one file. A line that is cut, unknown or missing makes the whole file count for nothing.
  [[nodiscard]] ResultFile ReadResultFile(std::string_view text);

} // namespace benchmark_report
