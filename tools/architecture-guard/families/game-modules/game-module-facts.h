// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// What the rules on the modules of the game are given, and their samples.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#modules-of-the-game
#pragma once

#include "../../core/evaluation.h"
#include "../../facts/game-module-uses.h"

#include <map>
#include <set>
#include <span>
#include <string>
#include <string_view>

namespace architecture_check
{
  inline constexpr auto kNativeInputOwners = "cmake/settings/native-input-owners.cmake";
  inline constexpr auto kTelemetryPorts = "cmake/settings/telemetry-ports.cmake";

  /** <file> may use <word>. The rows of one kind have words of one kind: a native input name, or a header by its path.
   */
  struct GameModulePermit
  {
    std::string file;
    std::string word;
    int line = 0;
  };

  struct GameModuleFacts
  {
    using Scope = TreeScope;

    const std::set<std::string>& names; ///< of all files, by their path from the root
    const std::set<std::string>& links;
    const std::map<std::string, GameModuleUses>& files; ///< those that have any
    std::span<const GameModulePermit> inputOwners;
    std::span<const GameModulePermit> telemetryPorts;
    std::span<const GameModulePermit> analysisHeaders; ///< of the engine, for the analysis of its telemetry
  };

  /** The files of <others> are there and empty, with a space between two; the rows stand in the file of their kind. */
  struct GameModuleSample
  {
    std::string_view file;
    std::string_view text;
    std::string_view others = {};
    std::string_view rows = {};
    bool linked = false;
  };

  bool HasFileBelow(const std::set<std::string>& names, std::string_view folder);

  /** The path that <header> names: the file beside <file> if it is there, else the place below src/, there or not. */
  std::string IncludedFile(const GameModuleFacts& tree, std::string_view file, std::string_view header);
} // namespace architecture_check
