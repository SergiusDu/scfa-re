// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Reads the whole grammar of GitHub's expressions by descent, one function for each strength of an operator.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#conditions-of-workflows
// The grammar: https://docs.github.com/en/actions/reference/workflows-and-actions/expressions

#include "read-expression.h"

#include "../facts/commands.h"

#include <array>
#include <utility>

namespace architecture_check
{
  namespace
  {
    struct Unreadable
    {};

    class ExpressionReader
    {
    public:
      explicit ExpressionReader(
        std::string_view text
      )
        : text_(text)
      {}

      WorkflowExpression Any()
      {
        // GitHub's own limit. It also keeps this reader within its stack.
        constexpr int deepest = 50;
        if (++depth_ > deepest) {
          throw Unreadable{};
        }
        auto expression = Chain(ExpressionKind::Or, "||", [&] {
          return Chain(ExpressionKind::And, "&&", [&] {
            return Equality();
          });
        });
        --depth_;
        return expression;
      }

      bool Take(
        std::string_view symbol
      )
      {
        SkipSpaces();
        if (!text_.substr(at_).starts_with(symbol)) {
          return false;
        }
        at_ += symbol.size();
        return true;
      }

      void Expect(
        std::string_view symbol
      )
      {
        if (!Take(symbol)) {
          throw Unreadable{};
        }
      }

      void ExpectEnd()
      {
        SkipSpaces();
        if (at_ != text_.size()) {
          throw Unreadable{};
        }
      }

      std::size_t At() const
      {
        return at_;
      }

    private:
      void SkipSpaces()
      {
        at_ = std::min(text_.find_first_not_of(" \t\r\n", at_), text_.size());
      }

      WorkflowExpression Chain(
        ExpressionKind kind,
        std::string_view symbol,
        const auto& operand
      )
      {
        auto first = operand();
        if (!Take(symbol)) {
          return first;
        }
        WorkflowExpression chain{kind, std::string(symbol), {}};
        chain.of.push_back(std::move(first));
        do {
          chain.of.push_back(operand());
        } while (Take(symbol));
        return chain;
      }

      WorkflowExpression Compare(
        const auto& symbols,
        const auto& operand
      )
      {
        auto left = operand();
        for (bool found = true; found;) {
          found = false;
          for (const auto& [symbol, kind] : symbols) {
            if (Take(symbol)) {
              WorkflowExpression both{kind, std::string(symbol), {}};
              both.of.push_back(std::move(left));
              both.of.push_back(operand());
              left = std::move(both);
              found = true;
              break;
            }
          }
        }
        return left;
      }

      WorkflowExpression Equality()
      {
        constexpr std::array equal{std::pair{"==", ExpressionKind::Equal}, std::pair{"!=", ExpressionKind::Unequal}};
        constexpr std::array order{
          std::pair{"<=", ExpressionKind::Order},
          std::pair{">=", ExpressionKind::Order},
          std::pair{"<", ExpressionKind::Order},
          std::pair{">", ExpressionKind::Order}
        };
        return Compare(equal, [&] {
          return Compare(order, [&] {
            return Unary();
          });
        });
      }

      WorkflowExpression Unary()
      {
        int nots = 0;
        while (Take("!")) {
          ++nots;
        }
        auto value = Value();
        for (; nots > 0; --nots) {
          WorkflowExpression negated{ExpressionKind::Not, "!", {}};
          negated.of.push_back(std::move(value));
          value = std::move(negated);
        }
        return value;
      }

      WorkflowExpression Value()
      {
        auto value = Primary();
        while (true) {
          if (Take(".")) {
            Append(value, {ExpressionKind::Text, Take("*") ? "*" : Name(), {}});
          } else if (Take("[")) {
            Append(value, Take("*") ? WorkflowExpression{ExpressionKind::Text, "*", {}} : Any());
            Expect("]");
          } else {
            return value;
          }
        }
      }

      static void Append(
        WorkflowExpression& value,
        WorkflowExpression place
      )
      {
        const bool plain = place.text == "*" ||
          (!place.text.empty() && !AsciiDigit(place.text.front()) && std::ranges::all_of(place.text, IsNamePart));
        if (value.kind == ExpressionKind::Reference && place.kind == ExpressionKind::Text && plain) {
          value.text += "." + AsciiLower(place.text);
          return;
        }
        WorkflowExpression part{ExpressionKind::Part, {}, {}};
        part.of.push_back(std::move(value));
        part.of.push_back(std::move(place));
        value = std::move(part);
      }

      WorkflowExpression Primary()
      {
        if (Take("(")) {
          auto inside = Any();
          Expect(")");
          return inside;
        }
        if (Take("'")) {
          return Text();
        }
        const char next = at_ < text_.size() ? text_[at_] : '\0';
        if (AsciiDigit(next) || std::string_view("+-.").contains(next)) {
          return Number();
        }
        std::string name = Name();
        if (Take("(")) {
          return Arguments(AsciiLower(name));
        }
        if (name == "true" || name == "false" || name == "null") {
          return {ExpressionKind::Constant, std::move(name), {}};
        }
        if (name == "NaN" || name == "Infinity") {
          return {ExpressionKind::Number, std::move(name), {}};
        }
        return {ExpressionKind::Reference, AsciiLower(name), {}};
      }

      WorkflowExpression Arguments(
        std::string function
      )
      {
        WorkflowExpression call{ExpressionKind::Call, std::move(function), {}};
        if (!Take(")")) {
          do {
            call.of.push_back(Any());
          } while (Take(","));
          Expect(")");
        }
        return call;
      }

      /** Behind the first quote. Two quotes are one of the text. */
      WorkflowExpression Text()
      {
        std::string content;
        while (true) {
          const auto quote = text_.find('\'', at_);
          if (quote == text_.npos) {
            throw Unreadable{};
          }
          content += text_.substr(at_, quote - at_);
          at_ = quote + 1;
          if (!text_.substr(at_).starts_with('\'')) {
            return {ExpressionKind::Text, std::move(content), {}};
          }
          content += '\'';
          ++at_;
        }
      }

      WorkflowExpression Number()
      {
        const auto begin = at_;
        const auto digits = [&](const auto& accepts) {
          const auto first = at_;
          while (at_ < text_.size() && accepts(text_[at_])) {
            ++at_;
          }
          return at_ > first;
        };
        const auto either = [&](std::string_view symbols) {
          const bool found = at_ < text_.size() && symbols.contains(text_[at_]);
          at_ += found ? 1 : 0;
          return found;
        };
        bool read = false;
        const auto rest = text_.substr(at_);
        if (rest.starts_with("0x") || rest.starts_with("0o")) {
          at_ += 2;
          read = digits([hex = rest[1] == 'x'](const char c) {
            return hex ? AsciiDigit(c) || (AsciiLower(c) >= 'a' && AsciiLower(c) <= 'f') : c >= '0' && c <= '7';
          });
        } else {
          either("+-");
          read = digits(AsciiDigit);
          if (either(".")) {
            read = digits(AsciiDigit) || read;
          }
          if (read && either("eE")) {
            either("+-");
            read = digits(AsciiDigit);
          }
        }
        if (!read || (at_ < text_.size() && (IsNamePart(text_[at_]) || text_[at_] == '.'))) {
          throw Unreadable{};
        }
        return {ExpressionKind::Number, std::string(text_.substr(begin, at_ - begin)), {}};
      }

      static bool IsNamePart(
        char c
      )
      {
        return IdentifierPart(c) || c == '-';
      }

      std::string Name()
      {
        SkipSpaces();
        const auto begin = at_;
        while (at_ < text_.size() && IsNamePart(text_[at_])) {
          ++at_;
        }
        const auto name = text_.substr(begin, at_ - begin);
        if (name.empty() || AsciiDigit(name.front()) || name.front() == '-') {
          throw Unreadable{};
        }
        return std::string(name);
      }

      std::string_view text_;
      std::size_t at_ = 0;
      int depth_ = 0;
    };
  } // namespace

  std::optional<std::vector<ExpressionInText>> ReadExpressions(
    std::string_view text
  )
  {
    constexpr std::string_view opened = "${{";
    std::vector<ExpressionInText> found;
    try {
      for (auto at = text.find(opened); at != text.npos;) {
        const auto begin = at + opened.size();
        ExpressionReader reader(text.substr(begin));
        auto expression = reader.Any();
        reader.Expect("}}");
        const auto end = begin + reader.At();
        found.push_back({at == 0 && end == text.size(), std::move(expression)});
        at = text.find(opened, end);
      }
    } catch (const Unreadable&) {
      return std::nullopt;
    }
    return found;
  }

  std::optional<WorkflowExpression> ReadCondition(
    std::string_view text
  )
  {
    auto inside = ReadExpressions(text);
    if (!inside) {
      return std::nullopt;
    }
    if (!inside->empty()) {
      return inside->front().whole ? std::move(inside->front().expression)
                                   : WorkflowExpression{ExpressionKind::Text, std::string(text), {}};
    }
    try {
      ExpressionReader reader(text);
      auto expression = reader.Any();
      reader.ExpectEnd();
      return expression;
    } catch (const Unreadable&) {
      return std::nullopt;
    }
  }
} // namespace architecture_check
