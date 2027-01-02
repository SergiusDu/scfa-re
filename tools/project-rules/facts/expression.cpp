// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Writes an expression of GitHub Actions in its one spelling.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#conditions-of-workflows

#include "expression.h"

namespace architecture_check
{
  namespace
  {
    std::string Joined(
      const std::vector<WorkflowExpression>& operands,
      std::string_view between
    )
    {
      std::string joined;
      for (const auto& operand : operands) {
        joined += (joined.empty() ? "" : std::string(between)) + Spelled(operand);
      }
      return joined;
    }
  } // namespace

  std::string Spelled(
    const WorkflowExpression& expression
  )
  {
    using enum ExpressionKind;
    switch (expression.kind) {
    case Text: {
      std::string quoted = "'";
      for (const char c : expression.text) {
        quoted += c == '\'' ? "''" : std::string(1, c);
      }
      return quoted + "'";
    }
    case Number:
    case Constant:
    case Reference:
      return expression.text;
    case Part:
      return Spelled(expression.of[0]) + "[" + Spelled(expression.of[1]) + "]";
    case Call:
      return expression.text + "(" + Joined(expression.of, ", ") + ")";
    case Not:
      return "!" + Spelled(expression.of[0]);
    case And:
      return "(" + Joined(expression.of, " && ") + ")";
    case Or:
      return "(" + Joined(expression.of, " || ") + ")";
    case Equal:
    case Unequal:
    case Order:
      return "(" + Joined(expression.of, " " + expression.text + " ") + ")";
    }
    return {};
  }
} // namespace architecture_check
