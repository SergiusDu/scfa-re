// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "ProgramCommands.h"

namespace benchmark_report
{
  inline constexpr char MicrosoftCompilerRefusal[] =
    "cl.exe is unsupported. The Microsoft-library comparison uses clang-cl with lld-link.";

  bool IsMicrosoftCompilerDriver(std::string_view path);

  /// What the compilers and the linker of `side` really get, a list for each list of `side.lists`: the words that their
  /// drivers make of those that the build asks for, asked with `-###`, which starts nothing. Two drivers read one word
  /// in two ways, and drop another one silently. Empty for a command of another program, of which its own words say
  /// all.
  ///
  /// Each list is asked for once, side by side on all processors. `work` is an empty folder for the few files that this
  /// needs.
  [[nodiscard]] std::expected<std::vector<std::vector<std::string>>, std::string> AskTheDrivers(
    const ProgramCommands& side,
    const SideFolders& folders,
    const std::string& work,
    bool windows,
    std::vector<std::vector<std::string>>* childPrograms = nullptr
  );

} // namespace benchmark_report
