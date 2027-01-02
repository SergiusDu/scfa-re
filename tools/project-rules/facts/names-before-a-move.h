// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Which former path without its ending is meant by a path of today, as the rules on names write both.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code
#pragma once

#include "exception-history.h"

#include <map>
#include <set>
#include <string>
#include <string_view>

namespace architecture_check
{
  /** A path in the key of a breach: a row of exceptions separates its key from its count by an equals sign. */
  std::string PathInKey(std::string_view path);

  /**
   * The former path by the present one, both without their ending. Only a path whose files all went to one other path
   * is there, and only if no file from elsewhere had or got that path. New files change nothing.
   * @param names every file after the change
   */
  std::map<std::string, std::string> PathsBeforeMove(const ChangedCode& change, const std::set<std::string>& names);
} // namespace architecture_check
