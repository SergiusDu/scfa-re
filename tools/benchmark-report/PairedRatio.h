// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <span>

namespace benchmark_report
{

  /// What the pairs of several machines say about the candidate against the baseline.
  enum class Verdict
  {
    Faster,
    Slower,
    AsFast,
    NotDecided
  };

  /// A ratio of times, candidate / baseline, with the interval that holds the true one.
  struct PairedRatio
  {
    double ratio = 1.0;
    double least = 0.0; ///< lower end of the interval
    double most = 0.0;  ///< upper end; infinite for a single machine
    Verdict verdict = Verdict::NotDecided;
  };

  /// Two builds without a shown difference are as fast as each other when the interval leaves no room for this one.
  inline constexpr double DifferenceThatMatters = 0.02;

  /// Upper quantile of Student's t: the value that a variable with `freedom` degrees exceeds with probability `tail`.
  /// @param tail     between 0 and 0.5
  /// @param freedom  at least 1
  [[nodiscard]] double StudentQuantile(double tail, unsigned freedom);

  /// Judges one part of the program over all machines.
  ///
  /// @param logRatios  for each machine the mean of ln(candidate / baseline) of its pairs: one machine is one sample,
  /// however many pairs it ran
  /// @param parts      how many parts are judged together. All intervals hold at once with 95 %, so more parts make
  /// each wider:
  ///                   a build against itself would else look faster in one part of twenty
  /// @see https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md
  [[nodiscard]] PairedRatio JudgePart(std::span<const double> logRatios, unsigned parts);

} // namespace benchmark_report
