// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Refuses a simulation object whose compiler has read a file from a folder that is closed to the simulation.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
#pragma once

#include "../compiler-evidence.h"

namespace scfa::simulation_includes
{
  struct CompiledFilesQuestion
  {
    fs::path build;
    fs::path commands;            ///< the record of the compile commands: configured-commands.h
    fs::path graph;               ///< where the graph of all inputs is written, or empty: only a test reads it
    std::vector<fs::path> closed; ///< folders whose files no object may read, by their keys
  };

  struct CompiledFilesCount
  {
    std::size_t objects = 0;
    std::size_t precompiled = 0;
    std::size_t files = 0; ///< that the compiler has read for them, each counted once
  };

  CompiledFilesCount CheckCompiledFiles(const CompiledFilesQuestion& question);
} // namespace scfa::simulation_includes
