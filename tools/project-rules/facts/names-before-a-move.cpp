// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Which former path without its ending is meant by a path of today, as the rules on names write both.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code
#include "names-before-a-move.h"

namespace architecture_check
{
  namespace
  {
    std::string WithoutEnding(
      const std::string& file
    )
    {
      const auto name = file.rfind('/') + 1;
      const auto ending = file.rfind('.');
      return ending == file.npos || ending <= name ? file : file.substr(0, ending);
    }
  } // namespace

  std::string PathInKey(
    const std::string_view path
  )
  {
    std::string result;
    for (const char letter : path) {
      if (letter == '%' || letter == '=') {
        result += letter == '%' ? "%25" : "%3D";
      } else {
        result += letter;
      }
    }
    return result;
  }

  std::map<std::string, std::string> PathsBeforeMove(
    const ChangedCode& change,
    const std::set<std::string>& names
  )
  {
    std::map<std::string, std::set<std::string>> before;
    std::map<std::string, std::set<std::string>> after;
    for (const auto& [to, from] : change.movedFrom) {
      before[WithoutEnding(to)].insert(WithoutEnding(from));
      after[WithoutEnding(from)].insert(WithoutEnding(to));
    }
    std::map<std::string, std::string> moved;
    if (before.empty()) {
      return moved;
    }
    for (const auto& file : names) { // a file that stayed keeps its path for itself
      const auto path = WithoutEnding(file);
      if (
        !change.movedFrom.contains(file) && !change.young.contains(file) &&
        (before.contains(path) || after.contains(path))
      ) {
        before[path].insert(path);
        after[path].insert(path);
      }
    }
    for (const auto& [path, former] : before) {
      if (former.size() == 1 && *former.begin() != path && after.at(*former.begin()).size() == 1) {
        moved.emplace(path, *former.begin());
      }
    }
    return moved;
  }
} // namespace architecture_check
