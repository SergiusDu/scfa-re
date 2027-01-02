// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Reads the named arguments of the game engine's standalone gate program.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#pragma once

#include "System.h"

#include <format>
#include <map>
#include <string>
#include <vector>

namespace scfa::gates
{
  /**
   * The words <name>=<value> of the command.
   */
  class GateOptions
  {
  public:
    GateOptions(
      int count,
      char** words
    )
    {
      for (const std::string& word : std::vector<std::string>(words, words + count)) {
        const std::size_t at = word.find('=');
        if (at == std::string::npos) {
          throw Failure(std::format("'{}' is no <name>=<value>", word));
        }
        values_[word.substr(0, at)] = word.substr(at + 1);
      }
    }

    [[nodiscard]] std::string Get(
      const std::string& name
    ) const
    {
      const auto found = values_.find(name);
      if (found == values_.end() || found->second.empty()) {
        throw Failure(std::format("it needs {}=<value>", name));
      }
      return found->second;
    }

    [[nodiscard]] std::string GetOr(
      const std::string& name,
      const std::string& other
    ) const
    {
      const auto found = values_.find(name);
      return found == values_.end() ? other : found->second;
    }

  private:
    std::map<std::string, std::string> values_;
  };

} // namespace scfa::gates
