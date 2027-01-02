// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// CMake operands and their visibly literal bindings.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
#pragma once

#include "commands.h"

namespace architecture_check
{
  inline std::string_view OperandPrefix(
    const std::string_view operand
  )
  {
    for (auto at = operand.find('$'); at != std::string_view::npos; at = operand.find('$', at + 1)) {
      const auto rest = operand.substr(at);
      if (
        rest.starts_with("${") || rest.starts_with("$ENV{") || rest.starts_with("$CACHE{") || rest.starts_with("$<")
      ) {
        return operand.substr(0, at);
      }
    }
    return operand;
  }

  using OperandBindings = std::map<std::string, std::vector<std::string>, std::less<>>;

  inline std::vector<std::string> ResolveOperand(
    const OperandBindings& bindings,
    const std::string_view operand
  )
  {
    std::vector<std::string> values{std::string(operand)};
    for (const auto& [name, literals] : bindings) {
      const auto needle = "${" + name + '}';
      if (!operand.contains(needle)) {
        continue;
      }
      std::vector<std::string> expanded;
      for (const auto& before : values) {
        for (const auto& literal : literals) {
          std::string word = before;
          for (std::size_t at = 0; (at = word.find(needle, at)) != std::string::npos;) {
            if (at != 0 && word[at - 1] == '\\') {
              at += needle.size();
            } else {
              word.replace(at, needle.size(), literal);
              at += literal.size();
            }
          }
          expanded.push_back(std::move(word));
        }
      }
      values = std::move(expanded);
    }
    return values;
  }
} // namespace architecture_check
