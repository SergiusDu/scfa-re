// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "PairedRatio.h"

#include <cmath>
#include <limits>

namespace benchmark_report
{
  namespace
  {

    // The regularized incomplete beta function I_x(a, b) by its continued fraction (Lentz),
    // https://dlmf.nist.gov/8.17#v
    double IncompleteBeta(
      const double a,
      const double b,
      const double x
    )
    {
      if (x <= 0.0 || x >= 1.0) {
        return x <= 0.0 ? 0.0 : 1.0;
      }
      if (x > (a + 1.0) / (a + b + 2.0)) { // the fraction converges fast on the other side only
        return 1.0 - IncompleteBeta(b, a, 1.0 - x);
      }
      constexpr double Tiny = 1e-300;
      double c = 1.0;
      double d = 1.0 - (a + b) * x / (a + 1.0);
      d = 1.0 / (std::abs(d) < Tiny ? Tiny : d);
      double fraction = d;
      for (int m = 1; m < 1000; ++m) {
        const double even = m * (b - m) * x / ((a + 2.0 * m - 1.0) * (a + 2.0 * m));
        const double odd = -(a + m) * (a + b + m) * x / ((a + 2.0 * m) * (a + 2.0 * m + 1.0));
        double step = 1.0;
        for (const double term : {even, odd}) {
          d = 1.0 + term * d;
          d = 1.0 / (std::abs(d) < Tiny ? Tiny : d);
          c = 1.0 + term / c;
          c = std::abs(c) < Tiny ? Tiny : c;
          step = d * c;
          fraction *= step;
        }
        if (std::abs(step - 1.0) < 1e-14) {
          break;
        }
      }
      const double front = std::lgamma(a + b) - std::lgamma(a) - std::lgamma(b) + a * std::log(x) + b * std::log1p(-x);
      return std::exp(front) * fraction / a;
    }

  } // namespace

  double StudentQuantile(
    const double tail,
    const unsigned freedom
  )
  {
    const double n = freedom;
    const auto above = [n](const double t) {
      return 0.5 * IncompleteBeta(n / 2.0, 0.5, n / (n + t * t));
    };
    double low = 0.0;
    double high = 1.0;
    while (above(high) > tail) {
      high *= 2.0;
    }
    for (int i = 0; i < 200 && low < high; ++i) {
      const double middle = low + (high - low) / 2.0;
      (above(middle) > tail ? low : high) = middle;
    }
    return high;
  }

  PairedRatio JudgePart(
    const std::span<const double> logRatios,
    const unsigned parts
  )
  {
    const auto machines = logRatios.size();
    double sum = 0.0;
    for (const double value : logRatios) {
      sum += value;
    }
    const double mean = machines ? sum / double(machines) : 0.0;
    PairedRatio answer{.ratio = std::exp(mean), .least = 0.0, .most = std::numeric_limits<double>::infinity()};
    if (machines < 2) {
      return answer;
    }
    double squares = 0.0;
    for (const double value : logRatios) {
      squares += (value - mean) * (value - mean);
    }
    const double error = std::sqrt(squares / double(machines - 1) / double(machines));
    const double reach = StudentQuantile(0.025 / parts, unsigned(machines - 1)) * error;
    answer.least = std::exp(mean - reach);
    answer.most = std::exp(mean + reach);
    if (answer.most < 1.0) {
      answer.verdict = Verdict::Faster;
    } else if (answer.least > 1.0) { // a loss is one, however small
      answer.verdict = Verdict::Slower;
    } else if (answer.least > 1.0 - DifferenceThatMatters && answer.most < 1.0 + DifferenceThatMatters) {
      answer.verdict = Verdict::AsFast;
    }
    return answer;
  }

} // namespace benchmark_report
