// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Reads the expressions in a value of a workflow.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#conditions-of-workflows
#pragma once

#include "../facts/expression.h"

#include <optional>

namespace architecture_check
{
  struct ExpressionInText
  {
    bool whole; ///< the text is this expression and nothing else
    WorkflowExpression expression;
  };

  /** Each `${{ }}` of a decoded value, in its order. Nothing when GitHub's grammar does not have one of them. */
  std::optional<std::vector<ExpressionInText>> ReadExpressions(std::string_view text);

  /**
   * The condition that a decoded `if` asks. Nothing when GitHub's grammar does not have it.
   *
   * @note With a word or a line break beside `${{ }}` GitHub sees a text that is not empty, so the job or step always
   * runs, whatever stands in the brackets
   * ([actionlint](https://github.com/rhysd/actionlint/blob/914e7df21a07ef503a81201c76d2b11c789d3fca/docs/checks.md#if-cond-constant)).
   * The answer is that text.
   */
  std::optional<WorkflowExpression> ReadCondition(std::string_view text);
} // namespace architecture_check
