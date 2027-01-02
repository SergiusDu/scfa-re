// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checks the issue references in each contiguous group of workflow comments.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "unfinished-comments.h"

#include "../../facts/comment-content.h"

namespace architecture_check
{
  void WorkflowUnfinishedComments::Judge(
    const Facts& file,
    Faults& faults
  )
  {
    VisitWorkflowCommentGroups(file, [&](const std::vector<WorkflowComment>& comments) {
      for (std::size_t at = 0; at < comments.size(); ++at) {
        const auto& said = comments[at];
        if (!NamesUnfinishedWork(said.text) || CommentNamesNearbyIssue(comments, at)) {
          continue;
        }
        faults.push_back(
          {id,
           file.path,
           said.line,
           {},
           "something is left for later and no issue is named: " + said.text,
           "Link the issue from the same comment"}
        );
      }
    });
  }
} // namespace architecture_check
