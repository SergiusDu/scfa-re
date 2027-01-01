// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Follows the inputs that name what is checked out.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "branch-input.h"

namespace architecture_check
{
  namespace
  {
    /** The input that this value is, by its spelling, or nothing. An input has two contexts. */
    std::string InputOf(
      const WorkflowExpression& value
    )
    {
      const auto& context = value.kind == ExpressionKind::Part ? value.of[0] : value;
      const bool input = IsOf(context, "inputs") || IsOf(context, "github.event.inputs");
      return input ? Spelled(value) : std::string{};
    }

    std::string NameOf(
      std::string_view input
    )
    {
      return std::string(input.substr(input.rfind('.') + 1));
    }

    /** `a || (b || c)` as a, b and c: the first one that is not empty is taken. */
    std::vector<const WorkflowExpression*> Alternatives(
      const WorkflowExpression& expression
    )
    {
      if (expression.kind != ExpressionKind::Or) {
        return {&expression};
      }
      std::vector<const WorkflowExpression*> all;
      for (const auto& operand : expression.of) {
        const auto inside = Alternatives(operand);
        all.insert(all.end(), inside.begin(), inside.end());
      }
      return all;
    }

    /** Whether it is the commit of the run when nobody wrote a word. */
    bool IsCommitOfTheRun(
      const WorkflowExpression& expression
    )
    {
      const auto all = Alternatives(expression);
      const auto commit = std::ranges::find_if(all, [](const WorkflowExpression* value) {
        return IsOf(*value, "github.sha");
      });
      return commit == all.end() - 1 && std::ranges::all_of(all, [](const WorkflowExpression* value) {
        return value->kind == ExpressionKind::Reference;
      });
    }

    /** The text that is taken without the input `name`, or nothing. */
    std::string NamedByItself(
      const WorkflowExpression& expression,
      const std::set<std::string>& names
    )
    {
      std::string named;
      VisitExpression(expression, [&](const WorkflowExpression& part) {
        bool behindInput = false;
        for (const auto* value : Alternatives(part)) {
          if (const auto input = InputOf(*value); !input.empty() && names.contains(NameOf(input))) {
            behindInput = true;
          } else if (behindInput && named.empty() && value->kind == ExpressionKind::Text) {
            named = value->text;
          }
        }
      });
      return named;
    }

    void VisitUses(
      const WorkflowFile& file,
      const auto& visit
    )
    {
      std::ranges::for_each(file.expressions, visit);
      for (const auto& job : file.jobs) {
        std::ranges::for_each(job.expressions, visit);
      }
    }
  } // namespace

  void WorkflowBranchInput::Judge(
    const Facts& file,
    Faults& faults
  )
  {
    const auto tell = [&](int line, std::string found, const char* next) {
      faults.push_back({std::string(id), file.path, line, {}, std::move(found), next});
    };
    if (file.kind != WorkflowKind::Workflow) {
      return;
    }
    std::set<std::string> names;
    std::set<const WorkflowExpressionUse*> wrong;
    VisitUses(file, [&](const WorkflowExpressionUse& use) {
      if (use.field != "ref" && use.field != "REF") {
        return;
      }
      std::string input;
      VisitExpression(use.expression, [&](const WorkflowExpression& part) {
        if (const auto found = InputOf(part); !found.empty()) {
          names.insert(NameOf(found));
          input = input.empty() ? found : input;
        }
      });
      if (!input.empty() && !(use.whole && IsCommitOfTheRun(use.expression))) {
        tell(use.line, "without `" + input + "` it is not the commit of the run", "End it with `|| github.sha }}`");
        wrong.insert(&use);
      }
    });
    VisitUses(file, [&](const WorkflowExpressionUse& use) {
      if (wrong.contains(&use)) {
        return;
      }
      if (const auto named = NamedByItself(use.expression, names); !named.empty()) {
        tell(use.line, "without the input it names `" + named + "` by itself", "Take github.ref_name");
      }
    });
    for (const auto& trigger : file.triggers) {
      if (!trigger.defaults) {
        continue;
      }
      for (const auto& [name, value] : trigger.defaults->value) {
        if (names.contains(AsciiLower(name)) && !value.text.empty()) {
          tell(
            value.line,
            "the input `" + AsciiLower(name) + "` has the default `" + value.text +
              "`, so a run of a branch builds that",
            "Leave it out: empty is the branch of the run"
          );
        }
      }
    }
  }
} // namespace architecture_check
