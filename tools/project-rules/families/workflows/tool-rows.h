// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Reads the existing CMake tool rows used by workflow value policies.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "inputs.h"

namespace architecture_check
{
  inline std::span<const Command> WorkflowToolRows(
    const WorkflowTree& tree
  )
  {
    const auto toolRows = tree.cmake.find("cmake/settings/tools.cmake");
    return toolRows == tree.cmake.end() ? std::span<const Command>{} : std::span(toolRows->second);
  }

  inline std::string_view WorkflowToolField(
    const Command& row,
    std::string_view field
  )
  {
    const auto found = std::ranges::find(row.words, field, &Word::text);
    return found != row.words.end() && found + 1 != row.words.end() ? std::string_view((found + 1)->text)
                                                                    : std::string_view{};
  }

  inline bool WorkflowMayWrite(
    std::span<const Command> rows,
    std::string_view file,
    std::string_view text
  )
  {
    const auto name = file.substr(file.rfind('/') + 1);
    const auto stem = name.substr(0, name.rfind('.'));
    return std::ranges::any_of(rows, [&](const Command& row) {
      return row.name == "scfa_workflow_writes" && row.words.size() >= 3 &&
        (row.words[0].text == "ANY" ||
         ((file.ends_with(".yml") || file.ends_with(".cmake")) && row.words[0].text == stem)) &&
        row.words[2].text.size() > 15 && text.contains(row.words[1].text);
    });
  }
} // namespace architecture_check
