// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Projects the pinned GitHub Flavored Markdown tree into source-located facts.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "read-markdown.h"
#include "fold-utf8-case.h"

#include <cmark-gfm.h>
#include <cmark-gfm-core-extensions.h>
#include <utf8.h>

#include <algorithm>
#include <map>
#include <memory>
#include <stdexcept>

namespace architecture_check
{
  namespace
  {
    using Parser = std::unique_ptr<cmark_parser, decltype(&cmark_parser_free)>;
    using Document = std::unique_ptr<cmark_node, decltype(&cmark_node_free)>;
    using Iterator = std::unique_ptr<cmark_iter, decltype(&cmark_iter_free)>;

    Parser OpenParser()
    {
      static const bool registered = [] {
        cmark_gfm_core_extensions_ensure_registered();
        return true;
      }();
      (void)registered;
      Parser parser(cmark_parser_new(CMARK_OPT_VALIDATE_UTF8 | CMARK_OPT_SOURCEPOS), cmark_parser_free);
      for (const auto* name : {"table", "autolink", "strikethrough", "tasklist"}) {
        auto* extension = cmark_find_syntax_extension(name);
        if (!extension || !cmark_parser_attach_syntax_extension(parser.get(), extension)) {
          throw std::runtime_error("cannot enable a Markdown extension");
        }
      }
      return parser;
    }

    std::string TextOf(
      cmark_node* root
    )
    {
      std::string text;
      const Iterator nodes(cmark_iter_new(root), cmark_iter_free);
      for (auto event = cmark_iter_next(nodes.get()); event != CMARK_EVENT_DONE; event = cmark_iter_next(nodes.get())) {
        if (event != CMARK_EVENT_ENTER) {
          continue;
        }
        auto* node = cmark_iter_get_node(nodes.get());
        const auto kind = cmark_node_get_type(node);
        if (kind == CMARK_NODE_TEXT || kind == CMARK_NODE_CODE) {
          text += cmark_node_get_literal(node);
        } else if (kind == CMARK_NODE_SOFTBREAK || kind == CMARK_NODE_LINEBREAK) {
          text += ' ';
        }
      }
      return text;
    }

    std::string AnchorText(
      std::string_view heading
    )
    {
      std::string letters;
      for (std::size_t at = 0; at < heading.size();) {
        int32_t point = 0;
        const auto start = reinterpret_cast<const uint8_t*>(heading.data() + at);
        const auto remaining = std::min<std::size_t>(4, heading.size() - at);
        const int size = cmark_utf8proc_iterate(start, static_cast<bufsize_t>(remaining), &point);
        if (size < 1) {
          ++at;
          continue;
        }
        if (point == ' ') {
          letters += '-';
        } else if (
          point == '_' || point == '-' || (point >= '0' && point <= '9') || (point >= 'a' && point <= 'z') ||
          (point >= 'A' && point <= 'Z') ||
          (point >= 128 && !cmark_utf8proc_is_space(point) && !cmark_utf8proc_is_punctuation(point))
        ) {
          letters.append(heading.substr(at, static_cast<std::size_t>(size)));
        }
        at += static_cast<std::size_t>(size);
      }
      return FoldUtf8Case(letters);
    }

    std::string UniqueAnchor(
      std::string_view text,
      std::map<std::string, std::size_t>& seen
    )
    {
      auto slug = AnchorText(text);
      const auto [at, first] = seen.try_emplace(slug, 0);
      if (first) {
        return slug;
      }
      std::string unique;
      do {
        unique = slug + '-' + std::to_string(++at->second);
      } while (!seen.try_emplace(unique, 0).second);
      return unique;
    }

    int SourceLine(
      cmark_node* node
    )
    {
      for (; node; node = cmark_node_parent(node)) {
        if (const int line = cmark_node_get_start_line(node); line > 0) {
          return line;
        }
      }
      return 1;
    }

    MarkdownTable TableOf(
      cmark_node* table
    )
    {
      MarkdownTable result{SourceLine(table), {}};
      for (auto* row = cmark_node_first_child(table); row; row = cmark_node_next(row)) {
        auto& cells = result.rows.emplace_back();
        for (auto* cell = cmark_node_first_child(row); cell; cell = cmark_node_next(cell)) {
          cells.push_back({SourceLine(cell), cmark_node_get_start_column(cell), TextOf(cell)});
        }
      }
      return result;
    }

    void AppendText(
      std::vector<MarkdownText>& where,
      cmark_node* node
    )
    {
      const int line = SourceLine(node);
      const int column = cmark_node_get_start_column(node);
      if (where.empty() || where.back().line != line) {
        where.push_back({line, column, cmark_node_get_literal(node)});
      } else {
        where.back().text += cmark_node_get_literal(node);
      }
    }
  } // namespace

  MarkdownFile ReadMarkdown(
    std::string_view path,
    std::string_view bytes
  )
  {
    const auto parser = OpenParser();
    cmark_parser_feed(parser.get(), bytes.data(), bytes.size());
    const Document document(cmark_parser_finish(parser.get()), cmark_node_free);
    MarkdownFile facts{};
    facts.path = path;
    facts.bytes = bytes.size();
    std::map<std::string, std::size_t> seen;
    int linked = 0;
    const Iterator nodes(cmark_iter_new(document.get()), cmark_iter_free);
    for (auto event = cmark_iter_next(nodes.get()); event != CMARK_EVENT_DONE; event = cmark_iter_next(nodes.get())) {
      auto* node = cmark_iter_get_node(nodes.get());
      const auto kind = cmark_node_get_type(node);
      if (event == CMARK_EVENT_EXIT) {
        if (kind == CMARK_NODE_LINK || kind == CMARK_NODE_IMAGE) {
          --linked;
        }
        continue;
      }
      const int line = SourceLine(node);
      const std::string_view type = cmark_node_get_type_string(node);
      if (kind == CMARK_NODE_HEADING) {
        auto text = TextOf(node);
        auto anchor = UniqueAnchor(text, seen);
        facts.headings.push_back({line, cmark_node_get_heading_level(node), std::move(text), std::move(anchor)});
      } else if (kind == CMARK_NODE_BLOCK_QUOTE && line == 3 && cmark_node_parent(node) == document.get()) {
        facts.introductoryQuote = true;
      } else if (kind == CMARK_NODE_LINK || kind == CMARK_NODE_IMAGE) {
        auto* label = cmark_node_first_child(node);
        const bool codeLabel = label && cmark_node_get_type(label) == CMARK_NODE_CODE && !cmark_node_next(label);
        facts.links.push_back({line, TextOf(node), cmark_node_get_url(node), kind == CMARK_NODE_IMAGE, codeLabel});
        ++linked;
      } else if (kind == CMARK_NODE_CODE_BLOCK || kind == CMARK_NODE_CODE) {
        const bool block = kind == CMARK_NODE_CODE_BLOCK;
        const auto info = block ? std::string_view(cmark_node_get_fence_info(node)) : std::string_view{};
        facts.code.push_back(
          {line, cmark_node_get_literal(node), std::string(info.substr(0, info.find_first_of(" \t"))), block}
        );
      } else if (type == "table") {
        facts.tables.push_back(TableOf(node));
      } else if (type == "table_cell") {
        for (auto* text : {&facts.prose, &facts.unlinked}) {
          if (!text->empty() && text->back().line == line) {
            text->back().text += ' ';
          }
        }
      }
      if (kind == CMARK_NODE_TEXT || kind == CMARK_NODE_CODE) {
        AppendText(facts.prose, node);
        if (!linked) {
          AppendText(facts.unlinked, node);
        } else if (
          !facts.unlinked.empty() && facts.unlinked.back().line == line && !facts.unlinked.back().text.ends_with(' ')
        ) {
          facts.unlinked.back().text += ' ';
        }
      } else if (kind == CMARK_NODE_HTML_BLOCK || kind == CMARK_NODE_HTML_INLINE) {
        facts.html.push_back({line, cmark_node_get_start_column(node), cmark_node_get_literal(node)});
      }
    }
    return facts;
  }
} // namespace architecture_check
