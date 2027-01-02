// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Writes and reads the record of the simulation's compile commands, whose layout is recorded-compile-commands.fbs.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
#pragma once

#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace scfa::simulation_includes
{
  /** One for each object of the simulation, some thousand. Read once, from the first to the last. */
  struct RecordedCommand
  {
    std::string source; ///< absolute, in UTF-8, as each path here
    std::string output;
    std::string directory; ///< in which the compiler starts
    bool precompiled;      ///< whether it makes the precompiled header
  };

  /** The bytes of the record. Equal commands give equal bytes. */
  std::string CompileCommandsRecord(std::span<const RecordedCommand> commands);

  /**
   * The commands of a record. Throws std::runtime_error when it is cut, broken, empty, of another format or version, or
   * not of the simulation. All of it is verified before the first field is read.
   */
  std::vector<RecordedCommand> ReadCompileCommandsRecord(std::string_view bytes);
} // namespace scfa::simulation_includes
