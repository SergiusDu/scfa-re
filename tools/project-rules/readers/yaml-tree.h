// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Owns the parsed YAML, resolves aliases and retains the original source locations.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include <rapidyaml.hpp>

#include <map>
#include <string>
#include <string_view>

namespace architecture_check::yaml
{
  using Node = ryml::ConstNodeRef;
  enum class Syntax
  {
    Yaml,
    Json
  };

  struct Error
  {
    int line;
    std::string text;
  };

  std::string_view View(ryml::csubstr text);

  struct Source
  {
    Node node;
    bool key;

    bool IsScalar() const;
    ryml::csubstr Text() const;
  };

  class Document
  {
  public:
    Document(std::string_view path, std::string_view bytes, Syntax syntax = Syntax::Yaml, bool locations = true);
    Document(const Document&) = delete;
    Document& operator=(const Document&) = delete;

    Node Root() const;
    int Line(Node node) const;
    int ScalarLine(Source source) const;
    std::size_t ScalarOffset(
      Source source
    ) const
    {
      return parser_.val_location(source.Text().str).offset;
    }
    Source Value(Node node) const;
    Source Key(Node node) const;
    [[noreturn]] void Wrong(Node node, std::string text) const;

  private:
    void IndexAliases();

    ryml::EventHandlerTree handler_;
    ryml::Parser parser_;
    ryml::Tree tree_;
    std::map<ryml::id_type, Source> keys_;
    std::map<ryml::id_type, Source> values_;
  };
} // namespace architecture_check::yaml
