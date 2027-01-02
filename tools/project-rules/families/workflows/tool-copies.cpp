// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks literal copies of runner labels and game versions against the tool rows.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "tool-values.h"

#include "runners.h"
#include "tool-rows.h"

namespace architecture_check
{
  namespace
  {
    bool WorkflowRunnerCopy(
      std::string_view label
    )
    {
      constexpr std::array kinds{"ubuntu-", "windows-", "macos-", "xcode-"};
      return std::ranges::any_of(kinds, [&](std::string_view name) {
        const auto suffix = label.substr(std::min(name.size(), label.size()));
        return label.starts_with(name) && (suffix == "latest" || (!suffix.empty() && AsciiDigit(suffix.front())));
      });
    }

    bool WorkflowGameNumber(
      std::string_view candidate
    )
    {
      return candidate.size() == 4 && candidate.starts_with('3') && std::ranges::all_of(candidate, AsciiDigit);
    }
  } // namespace

  void WorkflowToolValues::JudgeCopies(
    const Facts& tree,
    Faults& faults
  )
  {
    std::set<std::string_view> runners;
    std::set<std::string_view> games;
    for (const Command& row : WorkflowToolRows(tree)) {
      if (row.name != "scfa_tool" || row.words.size() < 2)
        continue;
      const auto name = std::string_view(row.words[1].text);
      const auto release = WorkflowToolField(row, "RELEASE");
      if (name.starts_with("runner"))
        runners.insert(release);
      if (name == "faf-game" || name == "faf-game-of-call-hashes")
        games.insert(release);
    }
    for (const WorkflowFile& file : tree.files) {
      const auto fault = [&](std::string_view value, int line) {
        faults.push_back(
          {std::string(id),
           file.path,
           line,
           {},
           std::string(value) + " is not what the tool rows name",
           "Use the copy from cmake/settings/tools.cmake"}
        );
      };
      const auto game = [&](std::string_view number, int line) {
        if (WorkflowGameNumber(number) && !games.contains(number))
          fault(number, line);
      };
      const auto fields = [&](const std::optional<WorkflowMap>& map, bool defaults = false) {
        if (!map)
          return;
        for (const auto& [name, scalar] : map->value) {
          const bool gameField = name == "game_version" || name == "game-version" || name.ends_with("GAME_VERSION");
          if ((defaults && scalar.quote) || gameField) {
            game(scalar.text, scalar.line);
          }
          if (gameField) {
            const auto text = std::string_view(scalar.text);
            for (std::size_t at = 0; at + 5 < text.size(); ++at) {
              const auto quote = text[at];
              if ((quote == '\'' || quote == '"') && text[at + 5] == quote) {
                game(text.substr(at + 1, 4), scalar.line);
              }
            }
          }
        }
      };
      fields(file.env);
      fields(file.defaults, true);
      for (const WorkflowTrigger& trigger : file.triggers)
        fields(trigger.defaults, true);
      for (const WorkflowJob& job : file.jobs) {
        fields(job.env);
        const auto runner = [&](std::string_view value, int line) {
          if (WorkflowRunnerCopy(value) && !runners.contains(value))
            fault(value, line);
        };
        VisitWorkflowRunnerLabels(job, [&](const WorkflowScalar& scalar) {
          runner(scalar.text, scalar.line);
        });
        for (const WorkflowExpressionUse& use : job.expressions) {
          const bool runnerLabels = use.field == "labels" && job.runner && job.runner->labels &&
            std::ranges::any_of(job.runner->labels->value, [&](const WorkflowScalar& label) {
              return label.line == use.line || label.sourceLine == use.line;
            });
          if (use.field != "runs-on" && !runnerLabels)
            continue;
          VisitExpression(use.expression, [&](const WorkflowExpression& expression) {
            if (expression.kind == ExpressionKind::Text)
              runner(expression.text, use.line);
          });
        }
      }
      VisitWorkflowSteps(file, [&](const WorkflowStep& step) {
        fields(step.env);
        fields(step.inputs);
      });
    }
  }
} // namespace architecture_check
