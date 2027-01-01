// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Finds the files that the rules on the modules of the game speak about.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#modules-of-the-game
#include "game-module-facts.h"

#include "../build/build-input.h"

#include <algorithm>

namespace architecture_check
{
  namespace
  {
    std::string Tidy(
      const std::string_view folder,
      const std::string_view header
    )
    {
      std::string spelled(header);
      std::ranges::replace(spelled, '\\', '/');
      return Normal(std::string(folder) + spelled);
    }
  } // namespace

  bool HasFileBelow(
    const std::set<std::string>& names,
    const std::string_view folder
  )
  {
    const auto found = names.lower_bound(std::string(folder));
    return found != names.end() && found->starts_with(folder);
  }

  std::string IncludedFile(
    const GameModuleFacts& tree,
    const std::string_view file,
    const std::string_view header
  )
  {
    auto beside = Tidy(file.substr(0, file.rfind('/') + 1), header);
    if (tree.names.contains(beside)) {
      return beside;
    }
    // Written with "..", it leads out of the folder of this file, also when no such file is there.
    auto below = Tidy(kEngineSources, header);
    return header.starts_with('.') && !tree.names.contains(below) ? beside : below;
  }
} // namespace architecture_check
