// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "ProgramCommands.h"

namespace benchmark_report
{

  struct ExecutableSection
  {
    std::string name;
    std::uint64_t address;
    std::uint64_t size;
  };

  /// What came out of a build: the size of the program, of each of its sections, and the libraries of the system that
  /// it asks for.
  struct BuiltProgram
  {
    std::uint64_t bytes = 0;
    std::uint64_t outside = 0; ///< of `bytes`, those in no section: names, tables of the file, gaps
    std::map<std::string, std::uint64_t> sections;
    std::vector<std::string> libraries; ///< sorted
    std::vector<ExecutableSection> executableSections;
  };

  /// Reads the answers of `llvm-objdump -h` and of the one for the libraries: `-p`, or `--macho --dylibs-used` for a
  /// program of a Mac.
  [[nodiscard]] BuiltProgram
  ReadBuiltProgram(std::string_view sections, std::string_view libraries, std::uint64_t bytes);

  /// Both programs side by side, a line for each size that differs and for each library that one side alone asks for.
  /// It is told and stops nothing: that the results differ is what a benchmark is made for.
  [[nodiscard]] std::string CompareBuiltPrograms(const BuiltProgram& baseline, const BuiltProgram& candidate);

} // namespace benchmark_report
