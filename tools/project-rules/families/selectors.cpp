// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Describes the selectors that supply the rule families.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "selectors.h"

namespace architecture_check
{
  std::string DescribeInput(
    std::string_view domain
  )
  {
    using namespace selection;
    if (domain == "C++ checks") {
      return FileInput<CppFile>::paths.Describe();
    }
    if (domain == "build files") {
      return FileInput<BuildFileFacts>::paths.Describe();
    }
    if (domain == "build commands") {
      return commands.Describe() + " + resolved CMake includes";
    }
    if (domain == "build and check texts") {
      return buildText.Describe() + " + resolved CMake includes and preset references";
    }
    if (domain == "workflow files") {
      return FileInput<WorkflowFile>::paths.Describe();
    }
    if (domain == "workflow tree") {
      return workflowTree.Describe() + " + compiled-cache producer and consumer commands";
    }
    if (domain == "Markdown guides") {
      return FileInput<GuideFile>::paths.Describe();
    }
    if (domain == "document tree") {
      return (FileInput<MarkdownFile>::paths + documentGuards).Describe() + " + repository paths and tool rows";
    }
    return std::string(domain);
  }
} // namespace architecture_check
