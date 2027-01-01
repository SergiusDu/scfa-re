// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// A family contributes its rule IDs, executed samples and coverage.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "registry.h"

namespace architecture_check
{
  std::span<const RuleFamily> RegisteredFamilies()
  {
    static const std::array families{
      RegisterBuild(),
      RegisterWorkflows(),
      RegisterDocuments(),
      RegisterSpecificNames(),
      RegisterIncludes(),
      RegisterGameModules()
    };
    return families;
  }
  std::span<const std::string_view> RuleIds()
  {
    static const auto ids = [] {
      std::vector<std::string_view> result;
      for (const auto& family : RegisteredFamilies()) {
        result.append_range(family.ids);
      }
      return result;
    }();
    return ids;
  }

  std::vector<SampleResult> CheckRuleSamples()
  {
    std::vector<SampleResult> samples;
    for (const auto& family : RegisteredFamilies()) {
      samples.append_range(family.samples());
    }
    return samples;
  }

  const std::map<std::string_view, SampleCounts>& RuleSampleCounts()
  {
    static const auto counts = [] {
      std::map<std::string_view, SampleCounts> result;
      for (const auto& sample : CheckRuleSamples()) {
        auto& count = result[sample.rule];
        if (SamplePassed(sample)) {
          if (sample.expected.empty()) {
            ++count.clean;
          } else {
            ++count.refused;
          }
        } else if (sample.evaluations != 0 || !sample.expected.empty()) {
          // A clean sample can also prove that its path is outside the selector.
          if (count.failed++ == 0) {
            count.firstFailure = "expected ";
            for (const auto& expected : sample.expected) {
              count.firstFailure += std::string(expected.file) + ':' + std::to_string(expected.line) + ' ' +
                std::string(expected.words) + "; ";
            }
            count.firstFailure += sample.expected.empty() ? "nothing; found" : "found";
            for (const auto& fault : sample.found) {
              count.firstFailure += ' ' + fault.file + ':' + std::to_string(fault.line) + ' ' + fault.found + ';';
            }
            count.firstFailure += sample.found.empty() ? " nothing" : "";
          }
        }
      }
      return result;
    }();
    return counts;
  }
} // namespace architecture_check
