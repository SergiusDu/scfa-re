// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Adapts rapidyaml callbacks, source locations and alias references.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#define RYML_SINGLE_HDR_DEFINE_NOW
#include "yaml-tree.h"

#include <algorithm>
#include <limits>
#include <utility>

static_assert(RYML_USE_ASSERT == 1, "The workflow parser requires rapidyaml bounds checks");

namespace architecture_check::yaml
{
  namespace
  {
    int LineNumber(
      const ryml::Location& place
    )
    {
      constexpr auto last = static_cast<std::size_t>(std::numeric_limits<int>::max() - 1);
      return place.line == ryml::npos ? 1 : static_cast<int>(std::min(place.line, last)) + 1;
    }

    ryml::Callbacks Callbacks()
    {
      ryml::Callbacks callbacks;
      callbacks.set_error_basic([](ryml::csubstr text, const ryml::ErrorDataBasic&, void*) {
        throw Error{1, std::string(View(text))};
      });
      callbacks.set_error_parse([](ryml::csubstr text, const ryml::ErrorDataParse& error, void*) {
        // The parser counts its own lines from 1, and the locations of the tree from 0.
        throw Error{std::max(LineNumber(error.ymlloc) - 1, 1), std::string(View(text))};
      });
      callbacks.set_error_visit([](ryml::csubstr text, const ryml::ErrorDataVisit&, void*) {
        throw Error{1, std::string(View(text))};
      });
      return callbacks;
    }
  } // namespace

  std::string_view View(
    ryml::csubstr text
  )
  {
    return text.empty() ? std::string_view{} : std::string_view(text.str, text.len);
  }

  bool Source::IsScalar() const
  {
    return key || node.has_val();
  }

  ryml::csubstr Source::Text() const
  {
    return key ? node.key() : node.val();
  }

  Document::Document(
    std::string_view path,
    std::string_view bytes,
    const Syntax syntax,
    const bool locations
  )
    : handler_(Callbacks())
    , parser_(&handler_, ryml::ParserOptions().locations(locations))
    , tree_(
        syntax == Syntax::Json
          ? ryml::parse_json_in_arena(&parser_, {path.data(), path.size()}, {bytes.data(), bytes.size()})
          : ryml::parse_in_arena(&parser_, {path.data(), path.size()}, {bytes.data(), bytes.size()})
      )
  {
    if (tree_.empty()) {
      throw Error{1, syntax == Syntax::Json ? "expected a JSON object" : "expected a YAML mapping"};
    }
    if (syntax == Syntax::Json) {
      return;
    }
    if (const auto root = tree_.crootref(); root.is_stream() && root.num_children() > 1) {
      // Every rule has to see the same document.
      Wrong(root[1], "expected one YAML document, and another one starts here");
    }
    IndexAliases();
  }

  Node Document::Root() const
  {
    const auto root = tree_.crootref();
    return root.is_stream() ? root[0] : root;
  }

  int Document::Line(
    Node node
  ) const
  {
    return LineNumber(node.location(parser_));
  }

  int Document::ScalarLine(
    Source source
  ) const
  {
    const auto text = source.Text();
    return text.str == nullptr ? Line(source.node) : LineNumber(parser_.val_location(text.str));
  }

  Source Document::Value(
    Node node
  ) const
  {
    return node.is_val_ref() ? values_.at(node.id()) : Source{node, false};
  }

  Source Document::Key(
    Node node
  ) const
  {
    return node.is_key_ref() ? keys_.at(node.id()) : Source{node, true};
  }

  [[noreturn]] void Document::Wrong(
    Node node,
    std::string text
  ) const
  {
    throw Error{Line(node), std::move(text)};
  }

  void Document::IndexAliases()
  {
    // Visit in source order. Each alias sees the closest preceding anchor of its name.
    // Keep node references so an alias can reuse facts without cloning a YAML subtree.
    std::map<std::string_view, Source, std::less<>> anchors;
    for (auto id = tree_.root_id(); id != ryml::NONE;) {
      const Node node{&tree_, id};
      const auto bind = [&](ryml::csubstr reference, auto& aliases) {
        const auto found = anchors.find(View(reference));
        if (found == anchors.end()) {
          Wrong(node, "unknown YAML alias " + std::string(View(reference)));
        }
        aliases.emplace(id, found->second);
      };
      if (node.has_key_anchor()) {
        anchors.insert_or_assign(View(node.key_anchor()), Source{node, true});
      } else if (node.is_key_ref()) {
        bind(node.key_ref(), keys_);
      }
      if (node.has_val_anchor()) {
        anchors.insert_or_assign(View(node.val_anchor()), Source{node, false});
      } else if (node.is_val_ref()) {
        bind(node.val_ref(), values_);
      }
      if (const auto first = tree_.first_child(id); first != ryml::NONE) {
        id = first;
        continue;
      }
      while (id != ryml::NONE && tree_.next_sibling(id) == ryml::NONE) {
        id = tree_.parent(id);
      }
      if (id != ryml::NONE) {
        id = tree_.next_sibling(id);
      }
    }
  }
} // namespace architecture_check::yaml
