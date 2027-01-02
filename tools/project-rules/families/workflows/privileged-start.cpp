// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Keeps privileged jobs out of forks and credentials away from benchmark workers.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#conditions-of-workflows

#include "privileged-start.h"

#include "started-commands.h"
#include "job-starts.h"

namespace architecture_check
{
  void WorkflowPrivilegedStart::Judge(
    const Facts& file,
    Faults& faults
  )
  {
    const auto startsBenchmark = [](const WorkflowJob& job) {
      return std::ranges::any_of(job.steps, [](const WorkflowStep& step) {
        return VisitWorkflowCommands(step, [](std::span<const Word> words) {
          return words.size() >= 2 && WorkflowArgument(words[1]) == "benchmark" &&
            (IsScfaCommand(words.front()) || words.front().text == R"(.\scfa.cmd)");
        });
      });
    };
    const bool benchmarksBuilds = file.path == benchmarkPath || std::ranges::any_of(file.jobs, startsBenchmark);
    const auto benchmarkFault = [&](int line, std::string found) {
      faults.push_back(
        {std::string(id),
         file.path,
         line,
         {},
         std::move(found) + ". Benchmark workers execute the compared builds and need no privileged inputs",
         "Use workflow permissions: {}, read-only job permissions for checkout, and a package without secrets"}
      );
    };
    const auto& rights = file.permissions;
    if (benchmarksBuilds && (!rights || rights->all || !rights->scopes || !rights->scopes->value.empty())) {
      benchmarkFault(rights ? rights->line : 1, "workflow-wide permissions must be empty for a benchmark workflow");
    }
    for (const auto& job : file.jobs) {
      const auto privilege = PrivilegeOf(file, job);
      if (!privilege) {
        continue;
      }
      if (benchmarksBuilds) {
        benchmarkFault(privilege->line, "the benchmark job `" + job.id.text + "` can use " + privilege->what);
      } else if (ItsConditionCanHold(job, {.here = false})) {
        faults.push_back(
          {std::string(id),
           file.path,
           job.condition ? job.condition->words.line : job.id.line,
           {},
           "the job `" + job.id.text + "` can use " + privilege->what + ", and can start in a fork",
           "Ask for github.repository == '" + std::string(kThisRepository) + "' in its own condition"}
        );
      }
    }
  }
} // namespace architecture_check
