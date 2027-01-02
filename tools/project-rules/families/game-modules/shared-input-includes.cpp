// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Refuses in the shared input core each header but its own and those of the C++ library.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#modules-of-the-game
#include "shared-input-includes.h"

#include "../build/build-input.h"

namespace architecture_check
{
  namespace
  {
    bool IsOwnHeader(
      const GameModuleFacts& tree,
      const std::string_view file,
      const std::string_view header
    )
    {
      const auto path = Normal(std::string(file.substr(0, file.rfind('/') + 1)) + std::string(header));
      return path.starts_with(kSharedInput) && tree.names.contains(path);
    }
  } // namespace

  void SharedInputIncludes::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    constexpr auto next =
      "Keep src/input free of the engine and of each system: take the value as an argument, or let an "
      "adapter in src/platform/input give it";
    const auto refuse = [&](const std::string& path, const int line, std::string_view key, const std::string& what) {
      faults.push_back({std::string(id), path, line, std::string(key), what, next});
    };
    for (auto link = tree.links.lower_bound(std::string(kSharedInput));
         link != tree.links.end() && link->starts_with(kSharedInput);
         ++link) {
      refuse(*link, 1, *link, "the shared input core has a link in place of a source");
    }
    for (auto entry = tree.files.lower_bound(std::string(kSharedInput));
         entry != tree.files.end() && entry->first.starts_with(kSharedInput);
         ++entry) {
      const auto& [path, uses] = *entry;
      for (const auto& use : uses.rows) {
        const auto header = uses.WordOf(use);
        const bool allowed = use.kind == GameModuleUseKind::QuotedInclude ? IsOwnHeader(tree, path, header)
                                                                          : header.find_first_of("./\\") == header.npos;
        if (use.kind != GameModuleUseKind::NativeInputName && !allowed) {
          refuse(path, static_cast<int>(use.line), header, "the shared input core includes " + std::string(header));
        }
      }
    }
  }
} // namespace architecture_check
