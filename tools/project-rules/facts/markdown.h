// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Source-located Markdown facts consumed by the document rules.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../core/rule.h"

namespace architecture_check
{
  struct MarkdownText
  {
    int line;
    int column;
    std::string text;
  };

  struct MarkdownHeading
  {
    int line;
    int level;
    std::string text;
    std::string anchor;
  };

  struct MarkdownLink
  {
    int line;
    std::string text;
    std::string target;
    bool image;
    bool codeLabel;
  };

  struct MarkdownCode
  {
    int line;
    std::string text;
    std::string language;
    bool block;
  };

  struct MarkdownTable
  {
    int line;
    std::vector<std::vector<MarkdownText>> rows;
  };

  struct MarkdownFile
  {
    using Scope = FileScope;

    std::string path;
    std::size_t bytes{};
    bool introductoryQuote{};
    std::vector<MarkdownHeading> headings;
    std::vector<MarkdownLink> links;
    std::vector<MarkdownCode> code;
    std::vector<MarkdownTable> tables;
    std::vector<MarkdownText> prose;
    std::vector<MarkdownText> unlinked;
    std::vector<MarkdownText> html;
  };

  struct GuideFile
  {
    using Scope = FileScope;
    const MarkdownFile& markdown;
  };
} // namespace architecture_check
