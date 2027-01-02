// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Writes which objects of the simulation have read each file, for the tests: the layout is simulation-file-readers.fbs.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace scfa::simulation_includes
{
  struct SimulationFileReaders
  {
    struct Object
    {
      std::string source;
      std::string output;
      bool precompiled;
      std::uint32_t includes; ///< the files that it has read beside its source
    };

    struct File
    {
      std::string path;
      std::vector<std::uint32_t> readers; ///< places in <objects>
    };

    std::vector<Object> objects;
    std::vector<File> files; ///< in the order of their paths
  };

  /** The bytes of the record. */
  std::string SimulationFileReadersRecord(const SimulationFileReaders& graph);
} // namespace scfa::simulation_includes
