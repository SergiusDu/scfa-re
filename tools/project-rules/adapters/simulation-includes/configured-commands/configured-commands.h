// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Finds in Ninja's own answers which command compiles each file of the simulation, before one of them has run.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
#pragma once

#include "../compiler-evidence.h"
#include "read-ninja-compile-commands.h"
#include "recorded-compile-commands.h"

namespace scfa::simulation_includes
{
  /**
   * The command behind each object of the simulation, in the order of the sources.
   * @param objectList the objects of the target, one on each line
   * @param commands   what Ninja says of the commands of the build
   */
  std::vector<RecordedCommand> PosixCommands(
    const fs::path& build,
    const fs::path& sourceList,
    const fs::path& objectList,
    std::span<const NinjaCompileCommand> commands
  );

  /** The same for the objects that the simulation takes from the whole engine, in the order of the objects. */
  std::vector<RecordedCommand> WindowsCommands(
    const fs::path& build,
    const fs::path& sourcesRoot,
    const fs::path& owner,
    const fs::path& sourceList,
    const fs::path& objectList,
    std::span<const NinjaCompileCommand> commands
  );
} // namespace scfa::simulation_includes
