// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Finds for each excused breach the one of the tree before the change that it is.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code
#pragma once

#include "../core/rule.h"
#include "../facts/source-tree.h"

#include <map>
#include <set>
#include <string>

namespace architecture_check
{
  /** The present path by the former one, in each spelling that a breach has for it. */
  struct PathsAfterMove
  {
    std::map<std::string, std::string> files;
    std::map<std::string, std::string> withoutEnding;
    std::map<std::string, std::string> inKeys; ///< without its ending, as PathInKey writes it
  };

  /**
   * Adds to `unmatched` each excused breach of `now` that matches none of `before`. When `before` lacks `rules.cmake`,
   * `marks.cmake`, `owners.cmake` or `specific-names.cmake`, it is judged by the one of `now`. A CMake command that
   * `before` has in another file matches as well, when all its words and its function are the same.
   * @param rulesBefore the rules of the tree before itself: what broke one of them without an exception is no older
   * breach.
   */
  void CompareBreaches(
    Tree before,
    const Tree& now,
    const PathsAfterMove& moved,
    const std::set<std::string>& rulesBefore,
    const std::string& today,
    Faults& unmatched
  );
} // namespace architecture_check
