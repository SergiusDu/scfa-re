// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Resolves relative document links in the inventory supplied to the rules.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "page-inputs.h"

#include "../build/build-input.h"

namespace architecture_check
{
  std::string DocumentLinkPath(
    std::string_view from,
    std::string_view target
  )
  {
    const auto path = target.substr(0, target.find('#'));
    if (path.empty()) {
      return std::string(from);
    }
    const auto folder = from.substr(0, from.rfind('/') + 1);
    return Normal(std::string(folder) + std::string(path));
  }

  bool DocumentPathExists(
    const DocumentTree& tree,
    std::string_view path
  )
  {
    const std::string name(path);
    if (tree.paths.contains(name)) {
      return true;
    }
    const auto prefix = name + '/';
    const auto found = tree.paths.lower_bound(prefix);
    return found != tree.paths.end() && found->starts_with(prefix);
  }
} // namespace architecture_check
