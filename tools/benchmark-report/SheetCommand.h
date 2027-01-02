// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <span>
#include <string_view>

namespace benchmark_report
{

  /// `benchmark_report sheet <control|code|options> --target <program> --ninja <file> --objdump <file>
  ///  --work <empty folder> --sheet <file>
  ///  --baseline <build folder> <where it lies> <checkout> --candidate <the same three>
  ///  [--read <what `read` wrote for the baseline> <and for the candidate>] [--question <file>]`
  ///
  /// `--question` names what may differ, a line for each: `source|<changed file of src>`, `new|` and `gone|` for one
  /// that a side alone has, or `row|<name>` with its words in the lines behind it, `was|<option>` on the baseline and
  /// `is|<option>` on the candidate. Without it nothing may.
  ///
  /// Prints what both sides are made with and in what they differ, and writes the whole into `--sheet`. Ends with 0
  /// when a benchmark may start, with 1 when it may not, and with 2 when it could not look: that is never a yes.
  int WriteSheet(std::span<const std::string_view> words);

  /// `benchmark_report read`: writes down what a side was made of, as soon as it is built and still lies where it was
  /// built. The other side is built with files of the same names, so nobody can look later. Ends with 0, or with 2 when
  /// it could not look.
  int WriteFilesRead(std::span<const std::string_view> words);

} // namespace benchmark_report
