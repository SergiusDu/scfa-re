// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// The values of a workflow in the kinds that GitHub knows: fields, scalars, lists, maps, conditions and expressions.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "../facts/workflow-document.h"
#include "yaml-tree.h"

#include <set>

namespace architecture_check
{
  /** Reads single values. What each of them is for is its reader's knowledge. */
  class WorkflowValues
  {
  protected:
    using Node = yaml::Node;

    WorkflowValues(
      std::string_view path,
      std::string_view bytes
    )
      : yaml_(path, bytes)
    {}

    void Fields(
      Node node,
      const auto& read
    ) const
    {
      const auto map = yaml_.Value(node);
      if (map.key || !map.node.is_map()) {
        yaml_.Wrong(node, "expected a YAML mapping");
      }
      std::set<std::string_view> seen;
      for (const auto child : map.node.children()) {
        const auto source = yaml_.Key(child);
        if (!source.IsScalar()) {
          yaml_.Wrong(child, "expected a scalar YAML key");
        }
        const auto key = yaml::View(source.Text());
        if (key == "<<" && !child.is_key_quoted()) {
          yaml_.Wrong(child, "YAML merge keys are unsupported in GitHub Actions");
        }
        if (!seen.insert(key).second) {
          yaml_.Wrong(child, "duplicate YAML key " + std::string(key));
        }
        read(key, child);
      }
    }

    void Items(
      Node node,
      const auto& read
    ) const
    {
      const auto seq = yaml_.Value(node);
      if (seq.key || !seq.node.is_seq()) {
        yaml_.Wrong(node, "expected a YAML sequence");
      }
      for (const auto item : seq.node.children()) {
        read(item);
      }
    }

    WorkflowScalar Scalar(Node node) const;
    WorkflowList List(Node node, bool scalarAllowed = false) const;
    WorkflowMap Map(Node node) const;
    WorkflowCondition Condition(Node node) const;

    /** Adds each expression of the value, whatever keys it stands under, so that a new one of GitHub hides none. */
    void Expressions(Node node, std::string_view field, WorkflowExpressionUses& uses, int depth = 0) const;

    yaml::Document yaml_;

  private:
    void AddExpressions(std::string_view text, Node node, std::string_view field, WorkflowExpressionUses& uses) const;
  };
} // namespace architecture_check
