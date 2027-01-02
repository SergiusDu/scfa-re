// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Projects namespace-scope object declarations from the C++ token stream.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#layers
#include "read-build-text.h"

#include <algorithm>
#include <array>

namespace architecture_check
{
  namespace
  {
    using Declaration = std::span<const Name>;

    enum class Initializer
    {
      Absent,
      Brace,
      Assignment
    };

    bool HasWord(
      Declaration declaration,
      std::string_view word
    )
    {
      return std::ranges::contains(declaration, word, &Name::text);
    }

    Declaration AfterTemplate(
      Declaration declaration
    )
    {
      if (declaration.size() < 2 || declaration[0].text != "template" || declaration[1].text != "<") {
        return declaration;
      }
      int depth = 0;
      for (std::size_t at = 1; at < declaration.size(); ++at) {
        depth += declaration[at].text == "<";
        depth -= declaration[at].text == ">";
        if (depth == 0) {
          return declaration.subspan(at + 1);
        }
      }
      return {};
    }

    bool TypeDeclaration(
      Declaration declaration,
      Initializer initializer
    )
    {
      constexpr std::array tags{"class", "struct", "union", "enum"};
      if (!std::ranges::contains(tags, declaration.front().text)) {
        return false;
      }
      return initializer == Initializer::Brace || declaration.size() == 2 ||
        (declaration.front().text == "enum" && declaration.size() == 3 &&
         (declaration[1].text == "class" || declaration[1].text == "struct"));
    }

    bool MutableObject(
      Declaration declaration,
      Initializer initializer
    )
    {
      declaration = AfterTemplate(declaration);
      if (declaration.size() < 2) {
        return false;
      }
      constexpr std::array other{"using", "typedef", "extern", "static_assert", "concept", "namespace"};
      if (std::ranges::contains(other, declaration.front().text) || TypeDeclaration(declaration, initializer)) {
        return false;
      }
      if (HasWord(declaration, "constexpr")) {
        return false;
      }
      auto topLevelConst = false;
      int templateDepth = 0;
      for (const Name& token : declaration) {
        const auto word = token.text;
        if (word == "<") {
          ++templateDepth;
        } else if (word == ">" && templateDepth > 0) {
          --templateDepth;
        } else if (templateDepth == 0) {
          if (word == "(") {
            // Parentheses before an initializer belong to the function declarator.
            return false;
          }
          if (word == "const") {
            topLevelConst = true;
          } else if (word == "*") {
            topLevelConst = false;
          }
        }
      }
      return !topLevelConst;
    }
  } // namespace

  std::vector<Name> ReadMutableNamespaceObjects(
    std::span<const Name> tokens
  )
  {
    struct Scope
    {
      bool namespaceBody;
      std::size_t start;
      bool initializing = false;
      bool endsStatement = true;
    };
    std::vector<Scope> scopes{{true, 0}};
    std::vector<Name> objects;
    std::size_t parentheses = 0;
    for (std::size_t at = 0; at < tokens.size(); ++at) {
      const auto word = tokens[at].text;
      auto& scope = scopes.back();
      if (word == "(") {
        ++parentheses;
      } else if (word == ")" && parentheses != 0) {
        --parentheses;
      } else if (word == "{") {
        const auto statement = tokens.subspan(scope.start, at - scope.start);
        const bool namespaceBody = scope.namespaceBody && parentheses == 0 && HasWord(statement, "namespace");
        if (
          scope.namespaceBody && !namespaceBody && !scope.initializing && parentheses == 0 &&
          MutableObject(statement, Initializer::Brace)
        ) {
          objects.push_back(statement.back());
        }
        scopes.push_back({namespaceBody, at + 1, false, parentheses == 0});
      } else if (word == "}" && scopes.size() > 1) {
        const auto endsStatement = scope.endsStatement;
        scopes.pop_back();
        if (endsStatement) {
          scopes.back().start = at + 1;
        }
      } else if ((word == ";" || word == "=") && parentheses == 0 && scope.namespaceBody) {
        const auto statement = tokens.subspan(scope.start, at - scope.start);
        if (
          !scope.initializing && MutableObject(statement, word == "=" ? Initializer::Assignment : Initializer::Absent)
        ) {
          objects.push_back(statement.back());
        }
        scope.initializing = word == "=";
        scope.start = at + 1;
      }
    }
    return objects;
  }
} // namespace architecture_check
