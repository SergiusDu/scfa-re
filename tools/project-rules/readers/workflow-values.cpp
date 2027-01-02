// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// The values of a workflow in the kinds that GitHub knows: fields, scalars, lists, maps, conditions and expressions.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "workflow-values.h"

#include "read-expression.h"

namespace architecture_check
{
  using yaml::View;

  WorkflowScalar WorkflowValues::Scalar(
    Node node
  ) const
  {
    const auto source = yaml_.Value(node);
    if (!source.IsScalar()) {
      yaml_.Wrong(node, "expected a YAML scalar");
    }
    const auto text = source.Text();
    const auto type = source.node.type();
    const bool single = source.key ? type.is_key_squo() : type.is_val_squo();
    const bool doubled = source.key ? type.is_key_dquo() : type.is_val_dquo();
    return {std::string(View(text)), yaml_.Line(node), yaml_.ScalarLine(source), single ? '\'' : doubled ? '"' : '\0'};
  }

  WorkflowList WorkflowValues::List(
    Node node,
    bool scalarAllowed
  ) const
  {
    WorkflowList list{{}, yaml_.Line(node)};
    if (scalarAllowed && yaml_.Value(node).IsScalar()) {
      list.value.push_back(Scalar(node));
    } else {
      Items(node, [&](Node item) {
        list.value.push_back(Scalar(item));
      });
    }
    return list;
  }

  WorkflowMap WorkflowValues::Map(
    Node node
  ) const
  {
    WorkflowMap map{{}, yaml_.Line(node)};
    Fields(node, [&](std::string_view name, Node value) {
      map.value.emplace(name, Scalar(value));
    });
    return map;
  }

  WorkflowCondition WorkflowValues::Condition(
    Node node
  ) const
  {
    auto words = Scalar(node);
    auto expression = ReadCondition(words.text);
    if (!expression) {
      yaml_.Wrong(node, "GitHub's grammar has no such condition: " + words.text);
    }
    return {std::move(words), std::move(*expression)};
  }

  void WorkflowValues::Expressions(
    Node node,
    std::string_view field,
    WorkflowExpressionUses& uses,
    int depth
  ) const
  {
    constexpr int deepest = 64; // An anchor whose value has an alias to itself has no end.
    if (depth > deepest) {
      yaml_.Wrong(node, "YAML is nested too deep");
    }
    const auto value = yaml_.Value(node);
    if (value.IsScalar()) {
      AddExpressions(View(value.Text()), node, field, uses);
      return;
    }
    for (const auto child : value.node.children()) {
      if (!value.node.is_map()) {
        Expressions(child, field, uses, depth + 1);
        continue;
      }
      const auto key = yaml_.Key(child).Text();
      AddExpressions(View(key), child, View(key), uses);
      Expressions(child, View(key), uses, depth + 1);
    }
  }

  void WorkflowValues::AddExpressions(
    std::string_view text,
    Node node,
    std::string_view field,
    WorkflowExpressionUses& uses
  ) const
  {
    auto found = ReadExpressions(text);
    if (!found) {
      yaml_.Wrong(node, "GitHub's grammar has no such expression as one in `" + std::string(field) + "`");
    }
    for (auto& [whole, expression] : *found) {
      uses.push_back({std::string(field), yaml_.Line(node), whole, std::move(expression)});
    }
  }
} // namespace architecture_check
