// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#declared-differences
#include "ClangSettingMeanings.h"

#include <algorithm>
#include <array>
#include <format>
#include <map>

namespace benchmark_report
{
  namespace
  {
    using namespace std::string_view_literals;
    using enum BuildDifferenceKind;
    struct ClangSettingWord
    {
      std::string_view spelling;
      std::string_view row;
      std::string_view property;
      std::string_view value;
    };

    constexpr std::array SettingWords{
      ClangSettingWord{"-O0", "optimize", "level", "0"},
      ClangSettingWord{"-O1", "optimize", "level", "1"},
      ClangSettingWord{"-O2", "optimize", "level", "2"},
      ClangSettingWord{"-O3", "optimize", "level", "3"},
      ClangSettingWord{"-Os", "optimize", "level", "size"},
      ClangSettingWord{"-Oz", "optimize", "level", "minimum-size"},
      ClangSettingWord{"-flto=thin", "thinlto", "mode", "thin"},
      ClangSettingWord{"-flto=full", "thinlto", "mode", "full"},
      ClangSettingWord{"-fno-lto", "thinlto", "mode", ""},
      ClangSettingWord{"-flto-visibility-public-std", "thinlto", "std-visibility", "public"},
      ClangSettingWord{"--lto-O", "optimize-link", "level", "*"},
      ClangSettingWord{"/opt:lldlto=", "optimize-link", "level", "*"},
      ClangSettingWord{"-ffp-contract=", "no-contraction", "contraction", "*"},
      ClangSettingWord{"-fmath-errno", "math-errno", "errno", "on"},
      ClangSettingWord{"-fno-math-errno", "math-errno", "errno", "off"},
      ClangSettingWord{"-frounding-math", "floating-point", "rounding", "dynamic"},
      ClangSettingWord{"-fno-rounding-math", "floating-point", "rounding", "nearest"},
      ClangSettingWord{"-ffast-math", "floating-point", "fast-math", "on"},
      ClangSettingWord{"-fno-fast-math", "floating-point", "fast-math", ""},
      ClangSettingWord{"-menable-no-infs", "floating-point", "no-infinities", "on"},
      ClangSettingWord{"-menable-no-nans", "floating-point", "no-nans", "on"},
      ClangSettingWord{"-fno-signed-zeros", "floating-point", "no-signed-zeros", "on"},
      ClangSettingWord{"-fno-trapping-math", "floating-point", "no-trapping-math", "on"},
      ClangSettingWord{"-fapprox-func", "floating-point", "approximate-functions", "on"},
      ClangSettingWord{"-mreassociate", "floating-point", "reassociation", "on"},
      ClangSettingWord{"-freciprocal-math", "floating-point", "reciprocal", "on"},
      ClangSettingWord{"-complex-range=", "floating-point", "complex-range", "*"},
      ClangSettingWord{"-fdenormal-fp-math=", "floating-point", "denormals", "*"},
      ClangSettingWord{"-fdenormal-fp-math-f32=", "floating-point", "float-denormals", "*"},
      ClangSettingWord{"-relaxed-aliasing", "aliasing", "relaxed", "on"},
      ClangSettingWord{"-fno-builtin", "math-calls", "builtins", "off"},
      ClangSettingWord{"-target-cpu ", "processor", "cpu", "*"},
      ClangSettingWord{"-tune-cpu ", "processor", "tune-cpu", "*"},
      ClangSettingWord{"-fexceptions", "exceptions", "exceptions", "on"},
      ClangSettingWord{"-fcxx-exceptions", "exceptions", "cxx-exceptions", "on"},
      ClangSettingWord{"-fexternc-nounwind", "exceptions", "extern-c-unwind", "off"},
      ClangSettingWord{"-exception-model=", "exceptions", "model", "*"},
      ClangSettingWord{"-funwind-tables=", "exceptions", "unwind-tables", "*"},
      ClangSettingWord{"-D NDEBUG", "no-assert", "macro", "1"},
      ClangSettingWord{"-D NDEBUG=", "no-assert", "macro", "*"},
      ClangSettingWord{"-U NDEBUG", "no-assert", "macro", ""},
      ClangSettingWord{"-stack-protector ", "stack-protector", "level", "*"},
      ClangSettingWord{"-fcf-protection=", "control-flow-protection", "mode", "*"},
      ClangSettingWord{"-cfguard", "control-flow-protection", "guard", "on"},
      ClangSettingWord{"-cfguard-no-checks", "control-flow-protection", "guard", "tables-only"},
      ClangSettingWord{"-ffunction-sections", "function-sections", "functions", "on"},
      ClangSettingWord{"-fdata-sections", "data-sections", "data", "on"},
      ClangSettingWord{"-fvisibility=", "hidden", "visibility", "*"},
      ClangSettingWord{"--icf=", "fold-equal", "folding", "*"},
      ClangSettingWord{"/opt:icf", "fold-equal", "folding", "all"},
      ClangSettingWord{"/opt:noicf", "fold-equal", "folding", "none"},
      ClangSettingWord{"-fprofile-instrument-use-path=", "profile", "input", "*"},
      ClangSettingWord{"-fprofile-sample-use=", "profile", "sample-input", "*"},
      ClangSettingWord{"-fprofile-instrument=", "record", "instrumentation", "*"},
      ClangSettingWord{"-debug-info-kind=", "names-for-a-debugger", "kind", "*"},
      ClangSettingWord{"-debugger-tuning=", "names-for-a-debugger", "tuning", "*"},
      ClangSettingWord{"-gcodeview", "names-for-a-debugger", "codeview", "on"}
    };

    using SettingValues = std::map<std::pair<std::string_view, std::string_view>, std::string_view>;

    bool MatchesSetting(
      const ClangSettingWord& meaning,
      std::string_view word
    )
    {
      return meaning.value == "*" ? word.starts_with(meaning.spelling) && word.size() > meaning.spelling.size()
                                  : word == meaning.spelling;
    }

    SettingValues ReadClangSettingWords(
      const std::string_view action,
      const std::span<const std::string> words,
      std::vector<BuildInputDifference>& differences
    )
    {
      SettingValues settings;
      for (const auto& word : words) {
        const std::string_view text(word);
        bool known = false;
        for (const auto& meaning : SettingWords) {
          const bool hasValue = meaning.value == "*";
          if (MatchesSetting(meaning, text)) {
            settings[{meaning.row, meaning.property}] = hasValue ? text.substr(meaning.spelling.size()) : meaning.value;
            known = true;
            break;
          }
        }
        if (known) {
          continue;
        }
        if (
          constexpr auto feature = "-target-feature "sv; text.starts_with(feature) &&
          text.size() > feature.size() + 1 && (text[feature.size()] == '+' || text[feature.size()] == '-')
        ) {
          settings[{"processor", text.substr(feature.size() + 1)}] = text.substr(feature.size(), 1);
        } else if (
          constexpr auto builtin = "-fno-builtin-"sv; text.starts_with(builtin) && text.size() > builtin.size()
        ) {
          settings[{"math-calls", text.substr(builtin.size())}] = "off";
        } else {
          differences.push_back(
            {std::format("{}: {} has no Clang setting meaning", action, word), {}, BuildDifferenceEvidence::Observed}
          );
        }
      }
      return settings;
    }
  } // namespace

  std::vector<std::string> ClangSettingWords(
    const std::span<const std::string> driverAnswer
  )
  {
    constexpr std::array families{
      "-O"sv,
      "-ffp"sv,
      "-fmath"sv,
      "-fno-math"sv,
      "-fprofile"sv,
      "-flto"sv,
      "-fno-lto"sv,
      "--lto-O"sv,
      "-target-feature "sv,
      "-fno-builtin"sv,
      "-stack-protector"sv,
      "-D NDEBUG"sv,
      "-U NDEBUG"sv,
      "-fdenormal-fp"sv,
      "-debug-info-kind"sv,
      "-debugger-tuning"sv
    };
    std::vector<std::string> settings;
    for (const auto& word : driverAnswer) {
      if (
        std::ranges::any_of(
          SettingWords,
          [&](const auto& spelling) {
        return MatchesSetting(spelling, word);
      }
        ) ||
        std::ranges::any_of(families, [&](const auto prefix) {
        return word.starts_with(prefix);
      })
      ) {
        settings.push_back(word);
      }
    }
    return settings;
  }

  std::vector<BuildInputDifference> CompareClangSettingMeanings(
    const std::string_view action,
    const std::span<const std::string> baseline,
    const std::span<const std::string> candidate
  )
  {
    std::vector<BuildInputDifference> differences;
    const auto left = ReadClangSettingWords(action, baseline, differences);
    const auto right = ReadClangSettingWords(action, candidate, differences);
    auto before = left.begin(), after = right.begin();
    while (before != left.end() || after != right.end()) {
      const bool beforeOnly = after == right.end() || (before != left.end() && before->first < after->first);
      const bool afterOnly = before == left.end() || (after != right.end() && after->first < before->first);
      const auto& [row, property] = afterOnly ? after->first : before->first;
      const auto oldValue = afterOnly ? std::string_view{} : before->second;
      const auto newValue = beforeOnly ? std::string_view{} : after->second;
      if (oldValue != newValue) {
        differences.push_back(
          {std::format(
             "{} {}: {} -> {}",
             action,
             property,
             oldValue.empty() ? "absent" : oldValue,
             newValue.empty() ? "absent" : newValue
           ),
           {{row == "profile" ? Profile : Settings, std::string(row)}},
           BuildDifferenceEvidence::Observed}
        );
      }
      if (!afterOnly) {
        ++before;
      }
      if (!beforeOnly) {
        ++after;
      }
    }
    return differences;
  }
} // namespace benchmark_report
