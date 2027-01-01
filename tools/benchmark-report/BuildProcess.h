// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "BuildStudy.h"

#include <optional>
#include <span>
#include <stdexcept>

namespace benchmark_report
{
  enum class BuildCommandAccounting : std::uint8_t
  {
    None,
    Observation
  };

  // An absent block delegates the environment to the calling preparation process.
  using BuildCommandEnvironment = std::optional<std::span<const std::string>>;

  inline void RequireBuildCommandEnvironment(
    BuildCommandEnvironment environment,
    const BuildCommandAccounting accounting
  )
  {
    if (!environment && accounting != BuildCommandAccounting::None) {
      throw std::runtime_error("an observed build command requires an explicit environment");
    }
  }

  struct BuildCommandResult
  {
    std::uint32_t status = 0;
    BuildUsage usage;
    std::string output;
  };

  /** Runs one build command. Inheriting the caller's environment is available for preparation. */
  BuildCommandResult RunBuildCommand(
    const std::filesystem::path& work,
    const std::filesystem::path& output,
    const std::vector<std::string>& command,
    BuildCommandEnvironment environment,
    BuildCommandAccounting accounting
  );

  std::optional<std::string> BuildEnvironmentValue(const char* name);
  bool BuildCommandsUseWindowsSyntax();
  bool BuildHostUsesMachO();
} // namespace benchmark_report
