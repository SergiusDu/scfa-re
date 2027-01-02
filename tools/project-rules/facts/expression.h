// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// An expression of GitHub Actions as its operators and operands.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#conditions-of-workflows
#pragma once

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

namespace architecture_check
{
  /** GitHub takes names and texts that differ in the case of a letter alone for the same. */
  constexpr char AsciiLower(
    const char c
  )
  {
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
  }

  inline std::string AsciiLower(
    std::string_view text
  )
  {
    std::string lower(text);
    std::ranges::transform(lower, lower.begin(), [](const char c) {
      return AsciiLower(c);
    });
    return lower;
  }

  enum class ExpressionKind
  {
    Text,
    Number,
    Constant,  ///< `true`, `false` or `null`
    Reference, ///< a value of a context by its whole path
    Part,      ///< `of[0]` at the place `of[1]`, where the place is computed or `of[0]` is no context
    Call,
    Not,
    And, ///< two operands or more
    Or,  ///< two operands or more
    Equal,
    Unequal,
    Order ///< one of `<`, `<=`, `>` and `>=`
  };

  struct WorkflowExpression
  {
    ExpressionKind kind;
    /** What the text says, the number or constant, the function, the comparison, or the path such as
     * `needs.plan.result`. Functions and paths are in lower case, and `secrets['X']` is `secrets.x`. */
    std::string text{};
    std::vector<WorkflowExpression> of{}; ///< the operands or arguments
  };

  /** One spelling for all expressions that differ in spaces, brackets without a meaning and case alone. */
  std::string Spelled(const WorkflowExpression& expression);

  /** Calls the visitor on the expression and on each one inside it. */
  void VisitExpression(
    const WorkflowExpression& expression,
    const auto& visit
  )
  {
    visit(expression);
    for (const auto& part : expression.of) {
      VisitExpression(part, visit);
    }
  }

  /** Whether `reference` is a value of `context`, or the whole of it. */
  inline bool IsOf(
    const WorkflowExpression& reference,
    std::string_view context
  )
  {
    const std::string_view path = reference.text;
    return reference.kind == ExpressionKind::Reference && path.starts_with(context) &&
      (path.size() == context.size() || path[context.size()] == '.');
  }
} // namespace architecture_check
