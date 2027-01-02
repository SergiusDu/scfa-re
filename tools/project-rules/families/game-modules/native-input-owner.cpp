// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Refuses a call for native input outside the files that own it, and an owner that makes no such call.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#modules-of-the-game
#include "native-input-owner.h"

#include <set>
#include <utility>

namespace architecture_check
{
  void NativeInputOwner::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    if (!HasFileBelow(tree.names, kSharedInput)) {
      return; // UnjudgedGameModules says so
    }
    using Use = std::pair<std::string_view, std::string_view>;
    std::set<Use> owned;
    for (const auto& row : tree.inputOwners) {
      owned.emplace(row.file, row.word);
    }
    std::set<Use> needed;
    for (const auto& [path, uses] : tree.files) {
      for (const auto& use : uses.rows) {
        if (use.kind != GameModuleUseKind::NativeInputName) {
          continue;
        }
        const auto name = uses.WordOf(use);
        if (owned.contains({path, name})) {
          needed.emplace(path, name);
          continue;
        }
        faults.push_back(
          {std::string(id),
           path,
           static_cast<int>(use.line),
           std::string(name),
           std::string(name) + " is for the platform's input adapters alone",
           "Take the input from the event that the shared input hands over: "
           "docs/development/build/CHECKS.md#modules-of-the-game"}
        );
      }
    }
    for (const auto& row : tree.inputOwners) {
      if (!needed.contains({row.file, row.word})) {
        faults.push_back(
          {std::string(id),
           kNativeInputOwners,
           row.line,
           row.word,
           row.file + " owns " + row.word + ", and nothing there uses it",
           "Take the name out of the row"}
        );
      }
    }
  }
} // namespace architecture_check
