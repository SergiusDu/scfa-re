// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Judges the condition of each job that only checks by the runs that it starts in.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#conditions-of-workflows

#include "check-start.h"

#include "job-starts.h"

namespace architecture_check
{
  namespace
  {
    constexpr std::string_view kByHand = "workflow_dispatch";
    constexpr WorkflowStart kForkByHand{.here = false, .event = kByHand};
    constexpr WorkflowStart kForkByHandAndWell{.here = false, .event = kByHand, .allWell = true};
    constexpr WorkflowStart kForkByItself{.here = false, .event = kByHand, .otherEvent = true};

    /** A value that has nothing to do with who may start a check, or nothing. */
    std::string OtherQuestion(
      const WorkflowJob& job
    )
    {
      std::string other;
      VisitExpression(job.condition->expression, [&](const WorkflowExpression& part) {
        if (part.kind != ExpressionKind::Reference && part.kind != ExpressionKind::Part) {
          return;
        }
        const bool who = part.text == "github.repository" || part.text == "github.event_name";
        const bool before = job.needs && std::ranges::any_of(job.needs->value, [&](const WorkflowScalar& name) {
          return IsOf(part, "needs.*") || IsOf(part, "needs." + AsciiLower(name.text));
        });
        if (other.empty() && !who && !before) {
          other = Spelled(part);
        }
      });
      return other;
    }

    std::string WrongStart(
      const WorkflowFile& file,
      const WorkflowJob& job
    )
    {
      for (const auto* before : JobsBefore(file, job)) {
        if (!CanStart(file, *before, kForkByHand)) {
          return "it waits for `" + before->id.text + "`, which runs in this repository alone";
        }
      }
      if (const auto other = job.condition ? OtherQuestion(job) : ""; !other.empty()) {
        return "its condition asks for `" + other + "`";
      }
      for (const auto& trigger : file.triggers) {
        const WorkflowStart here{.here = true, .event = trigger.event.text};
        if (!CanStart(file, job, {.here = true, .event = trigger.event.text, .allWell = true})) {
          return "`" + trigger.event.text + "` does not start it here";
        }
        if (job.condition && !AnswersAlike(job.condition->expression, here, kForkByHand)) {
          return CanStart(file, job, kForkByHandAndWell) ? "its condition asks one run for more than another"
                                                         : "nobody can start it by hand in a fork";
        }
      }
      return CanStart(file, job, kForkByItself) ? "it starts in a fork by itself" : "";
    }

    bool SaysWhoMayStart(
      const WorkflowExpression& condition
    )
    {
      return !ResultOf(condition, {.here = true}).canFail && !ResultOf(condition, kForkByHand).canFail &&
        !ResultOf(condition, kForkByItself).canHold;
    }
  } // namespace

  void WorkflowCheckStart::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    const auto tell = [&](std::string_view file, int line, std::string found, std::string next) {
      faults.push_back({std::string(id), std::string(file), line, {}, std::move(found), std::move(next)});
    };
    if (const auto& owner = tree.checkCondition; !owner || !SaysWhoMayStart(owner->expression)) {
      tell(
        kCheckCondition,
        owner ? owner->words.line : 1,
        "scfa_check_condition no longer says who may start a check: each run here, and in a fork a start by hand alone",
        "CONTRIBUTING.md, \"How to connect a check\", says how to change this rule on purpose"
      );
    }
    for (const auto& file : tree.files) {
      const auto* pullRequest = TriggerOf(file, "pull_request");
      if (!pullRequest || file.path == hereAloneOnPurpose) {
        continue;
      }
      bool checks = false;
      for (const auto& job : file.jobs) {
        if (PrivilegeOf(file, job)) {
          continue; // It is judged by workflow-privileged-start.
        }
        checks = true;
        if (const auto wrong = WrongStart(file, job); !wrong.empty()) {
          tell(
            file.path,
            job.condition ? job.condition->words.line : job.id.line,
            "the job `" + job.id.text + "` only checks, and " + wrong,
            "Take the words of scfa_check_condition as its condition"
          );
        }
      }
      if (checks && !TriggerOf(file, kByHand)) {
        tell(
          file.path,
          pullRequest->event.line,
          "nobody can start its checks by hand, so a fork cannot try them",
          "Add `workflow_dispatch:` to what starts it"
        );
      }
    }
  }
} // namespace architecture_check
