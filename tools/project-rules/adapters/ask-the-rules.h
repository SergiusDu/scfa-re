// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The rules of the build that a text shows: owners, layers, the form of a file, marks and exceptions. The command asks
// them of a checkout, tests/launch/BuildRules.cpp of copies with a planted fault.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
//
// GUARDED(checks): no rule here names a file of the project. What may break one is a row of
// cmake/settings/exceptions.cmake.
//   Why: a file that a rule passes by in silence is where the next fault comes in.
//   Guard: .github/scripts/pr-guards.js tells a maintainer about each change here and there.
//   To change it: https://github.com/Draiget/scfa-re/blob/master/docs/rules/a-change-to-a-check-needs-a-maintainer.md
#pragma once

#include "../facts/check-inventory.h"
#include "../facts/source-uses.h"

#include <cstddef>
#include <filesystem>
#include <istream>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace architecture_check
{
  using SourceReader = std::function<std::string(const std::string&, const std::filesystem::path&)>;
  /** <text> is that of the file, when a rule has read it already. */
  using SourceUsesReader =
    std::function<SourceUses(const std::string&, const std::filesystem::path&, const std::string* text)>;
  using InventoryReader = std::function<std::optional<char>(std::string_view)>;

  struct CheckOptions
  {
    std::size_t jobs = 1;
    bool targetOwners = false;
    std::filesystem::path store;
    std::filesystem::path program;
    bool showPage = false;
    std::filesystem::path verifyPage;
  };

  /** Whether a rule reads the file `name`. */
  bool IsRead(const std::string& name);
  std::vector<std::string> ReadNames(std::istream& names);

  /** The inputs of the build and workflow policies together. */

  /** @param names NUL-terminated paths, as `git ls-files -z` prints them. One that is not there was deleted, and git
   * was not told. A selector used with multiple jobs must be safe to call concurrently. */
  Tree ReadTree(
    const std::filesystem::path& root,
    std::istream& names,
    bool (*reads)(const std::string&) = IsRead,
    std::size_t jobs = 1,
    const SourceReader& read = {},
    const InventoryReader& inventory = {},
    const SourceUsesReader& uses = {}
  );

  Rows ReadRows(const Texts& texts);

  /** The registered rules of the architecture checker. */
  std::span<const std::string_view> RuleIds();

  std::vector<SampleResult> CheckRuleSamples();
  const std::map<std::string_view, SampleCounts>& RuleSampleCounts();
  Faults JudgeFiles(const Tree& tree);

  /** @param today as 2026-12-31: a rule that is off comes back after its last day. */
  Verdict Judge(const Tree& tree, const std::string& today);

  /** The faults for people: rule, place, what was found, why it matters, what to do and the page. */
  std::string Tell(const Verdict& verdict);

  int RunChecks(
    const std::filesystem::path& root,
    std::string inventory,
    std::ostream& out,
    const std::string& today,
    const CheckOptions& options
  );
} // namespace architecture_check
