// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Uses parsed scalar styles and positions to distinguish YAML comments from content.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "read-workflow-comments.h"

namespace architecture_check
{
  namespace
  {
    struct WorkflowScalarRegion
    {
      std::size_t begin;
      std::size_t end;
    };

    std::size_t QuoteEnd(
      std::string_view text,
      std::size_t begin,
      char quote
    )
    {
      for (auto at = begin; at < text.size(); ++at) {
        const auto c = text[at];
        if (
          at + 1 < text.size() && ((quote == '"' && c == '\\') || (quote == '\'' && c == '\'' && text[at + 1] == c))
        ) {
          ++at;
        } else if (c == quote) {
          return at + 1;
        }
      }
      return text.size();
    }

    std::size_t LineEnd(
      std::string_view text,
      std::size_t from
    )
    {
      return std::min(text.find('\n', from), text.size());
    }

    std::size_t BlockEnd(
      const yaml::Document& yaml,
      yaml::Source source,
      std::string_view text,
      std::size_t begin
    )
    {
      if (begin == 0 || source.Text().empty()) {
        return begin;
      }
      const auto header = text.rfind('\n', begin - 2) + 1;
      const auto headerText = text.substr(header, begin - header - 1);
      auto indentation = headerText.find_first_not_of(' ');
      if (source.node.has_key()) {
        const auto key = yaml.ScalarOffset({source.node, true});
        if (key >= header && key < begin) {
          indentation = key - header - (source.node.is_key_quoted() ? 1 : 0);
        }
      }
      const auto marker = headerText.substr(0, headerText.find('#')).find_last_of("|>");
      std::size_t bodyIndent = 0;
      if (marker != headerText.npos) {
        for (const char c : headerText.substr(marker + 1)) {
          if (c == ' ' || c == '\t')
            break;
          if (AsciiDigit(c))
            bodyIndent = indentation + static_cast<std::size_t>(c - '0');
        }
      }
      auto line = begin;
      for (; line < text.size();) {
        const auto end = LineEnd(text, line);
        const auto content = text.substr(line, end - line).find_first_not_of(" \r");
        if (content != text.npos) {
          if (content <= indentation || (bodyIndent && content < bodyIndent)) {
            break;
          }
          if (!bodyIndent) {
            bodyIndent = content;
          }
        }
        line = std::min(end + 1, text.size());
      }
      return line;
    }

    void ScalarRegions(
      const yaml::Document& yaml,
      yaml::Node node,
      std::string_view text,
      std::vector<WorkflowScalarRegion>& regions
    )
    {
      const auto add = [&](bool key, bool quoted, bool block) {
        if (!quoted && !block) {
          return;
        }
        const yaml::Source source{node, key};
        const auto at = yaml.ScalarOffset(source);
        if (at == 0 || at > text.size()) {
          return;
        }
        if (block) {
          const auto end = BlockEnd(yaml, source, text, at);
          regions.push_back({at, end});
        } else if (const char quote = text[at - 1]; quote == '"' || quote == '\'') {
          regions.push_back({at - 1, QuoteEnd(text, at, quote)});
        }
      };
      if (node.has_key() && !node.is_key_ref()) {
        add(true, node.is_key_quoted(), node.is_key_literal() || node.is_key_folded());
      }
      if (node.has_val() && !node.is_val_ref()) {
        add(false, node.is_val_quoted(), node.is_val_literal() || node.is_val_folded());
      }
      for (const auto child : node.children()) {
        ScalarRegions(yaml, child, text, regions);
      }
    }
  } // namespace

  std::vector<WorkflowComment> ReadWorkflowComments(
    const yaml::Document& yaml,
    std::string_view text
  )
  {
    std::vector<WorkflowScalarRegion> regions;
    ScalarRegions(yaml, yaml.Root(), text, regions);
    std::ranges::sort(regions, {}, &WorkflowScalarRegion::begin);
    auto region = regions.begin();
    std::vector<WorkflowComment> comments;
    int number = 0;
    for (std::size_t line = 0; line < text.size();) {
      ++number;
      const auto end = LineEnd(text, line);
      const auto row = text.substr(line, end - line);
      for (auto hash = row.find('#'); hash != row.npos; hash = row.find('#', hash + 1)) {
        if (hash != 0 && !std::string_view(" \t").contains(row[hash - 1])) {
          continue;
        }
        const auto at = line + hash;
        while (region != regions.end() && region->end <= at) {
          ++region;
        }
        if (region == regions.end() || at < region->begin) {
          comments.push_back({std::string(row.substr(hash + 1)), number, hash == row.find_first_not_of(" \t")});
          break;
        }
      }
      line = std::min(end + 1, text.size());
    }
    return comments;
  }
} // namespace architecture_check
