// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Compares an executed sample with each of its declared findings.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "evaluation.h"
#include "excused-findings.h"

namespace architecture_check
{
  bool SamplePassed(
    const SampleResult& sample
  )
  {
    if (sample.evaluations == 0 || sample.found.size() != sample.expected.size()) {
      return false;
    }
    for (std::size_t at = 0; at < sample.expected.size(); ++at) {
      const auto& expected = sample.expected[at];
      const auto& fault = sample.found[at];
      if (
        fault.rule != sample.rule || fault.file != expected.file || fault.line != expected.line ||
        !fault.found.contains(expected.words)
      ) {
        return false;
      }
    }
    return true;
  }
} // namespace architecture_check
