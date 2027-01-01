// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads from a configured build folder which compiler CMake has chosen for each source of the simulation.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
#pragma once

#include "../compiler-evidence.h"

#include <map>

namespace scfa::simulation_includes
{
  struct ConfiguredCompilers
  {
    std::string name; // the build type
    fs::path compiler; // of C++, which makes the precompiled header too
    std::map<fs::path, fs::path> sources; // the compiler of each source
  };

  /**
   * Stops when the folder is not of Ninja with one build type, or names no compiler for a source.
   * @param sourceList the sources of the target, one on each line
   */
  ConfiguredCompilers ReadConfiguredCompilers(
    const fs::path& build,
    const fs::path& owner,
    const fs::path& sourceList
  );
} // namespace scfa::simulation_includes
