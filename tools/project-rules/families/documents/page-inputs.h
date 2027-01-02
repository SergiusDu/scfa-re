// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Repository facts behind the rules on guides and rule pages.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../../facts/commands.h"
#include "../../facts/document-guards.h"
#include "../../facts/markdown-document.h"

#include <set>
#include <span>

namespace architecture_check
{
  inline constexpr std::string_view kRuleDocs = "docs/rules/";
  inline constexpr std::string_view kContributingDoc = "CONTRIBUTING.md";

  struct DocumentSource
  {
    std::string_view path;
    std::string_view text;
  };

  struct DocumentSample
  {
    DocumentSource main;
    std::span<const DocumentSource> others{};
  };

  struct DocumentTree
  {
    using Scope = TreeScope;
    std::span<const MarkdownFile> files;
    const std::set<std::string>& paths;
    const std::map<std::string, Commands>& commands;
    std::span<const GuardSource> guards;
    std::span<const std::string> presets; ///< the names of CMakePresets.json
  };

  std::string DocumentLinkPath(std::string_view from, std::string_view target);
  bool DocumentPathExists(const DocumentTree& tree, std::string_view path);
} // namespace architecture_check
