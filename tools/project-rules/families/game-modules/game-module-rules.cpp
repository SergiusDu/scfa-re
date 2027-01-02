// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Says which rules on the modules of the game have nothing to judge yet.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#modules-of-the-game
#include "game-module-rules.h"

namespace architecture_check
{
  std::vector<std::string> UnjudgedGameModules(
    const std::set<std::string>& names
  )
  {
    struct Subject
    {
      std::string_view rule;
      std::string_view folder;
    };
    constexpr std::array subjects{
      Subject{SharedInputIncludes::id, kSharedInput},
      Subject{NativeInputOwner::id, kSharedInput},
      Subject{TelemetryIncludes::id, kTelemetry}
    };
    std::vector<std::string> told;
    for (const auto& [rule, folder] : subjects) {
      if (!HasFileBelow(names, folder)) {
        told.push_back(
          std::string(rule) + " is off until " + std::string(folder) + " has a file: it judges that module"
        );
      }
    }
    return told;
  }
} // namespace architecture_check
