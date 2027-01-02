// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Identifies commands started by decoded workflow steps.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules
#pragma once

#include "workflow-document.h"

#include <array>
#include <span>

namespace architecture_check
{
  class WorkflowCommandScan
  {
  public:
    explicit WorkflowCommandScan(
      std::string_view text
    )
      : text_(text)
    {}

    bool AtStart(
      std::size_t word
    )
    {
      Advance(word);
      if (quote_ || comment_) {
        return false;
      }
      auto prefix = text_.substr(start_, word - start_);
      for (auto first = prefix.find_first_not_of(" \t"); first != prefix.npos;
           first = prefix.find_first_not_of(" \t")) {
        prefix.remove_prefix(first);
        const auto end = prefix.find_first_of(" \t");
        const auto token = prefix.substr(0, end);
        const auto variable = token.substr(0, token.find('='));
        const bool assignment = variable.size() < token.size() && !variable.empty() &&
          (AsciiLetter(variable.front()) || variable.front() == '_') && std::ranges::all_of(variable, IdentifierPart);
        constexpr std::array prefixes{
          "sh",
          "bash",
          "zsh",
          "if",
          "then",
          "elif",
          "else",
          "while",
          "until",
          "do",
          "!",
          "sudo",
          "env",
          "command",
          "exec",
          "time",
          "nohup"
        };
        if (!assignment && !std::ranges::contains(prefixes, token)) {
          return false;
        }
        prefix.remove_prefix(token.size());
      }
      return true;
    }

    bool Advance(
      std::size_t end
    )
    {
      const auto previous = stop_;
      for (; at_ < end; ++at_) {
        const char c = text_[at_];
        if (comment_) {
          if (c == '\n') {
            comment_ = false;
            start_ = at_ + 1;
            stop_ = start_;
          }
        } else if (escaped_) {
          escaped_ = false;
        } else if (c == '\\' && quote_ != '\'') {
          escaped_ = true;
        } else if (c == '$' && quote_ != '\'' && at_ + 1 < end && text_[at_ + 1] == '(') {
          quotes_.push_back(quote_);
          quote_ = 0;
          start_ = at_ + 2;
          stop_ = start_;
          ++at_;
        } else if (quote_) {
          if (c == quote_) {
            quote_ = 0;
          }
        } else if (c == '\'' || c == '"') {
          quote_ = c;
        } else if (c == '#' && (at_ == 0 || std::string_view(" \t\n;|&(").contains(text_[at_ - 1]))) {
          comment_ = true;
          commentAt_ = at_;
        } else if (std::string_view("\n;|&(").contains(c)) {
          if (c == '(') {
            quotes_.push_back(0);
          }
          start_ = at_ + 1;
          stop_ = start_;
        } else if (c == ')') {
          if (!quotes_.empty()) {
            quote_ = quotes_.back();
            quotes_.pop_back();
          }
          stop_ = at_ + 1;
        }
      }
      return stop_ != previous || comment_;
    }

    std::optional<std::size_t> StartInside(
      const Word& word
    )
    {
      Advance(word.end);
      return start_ > word.begin && start_ < word.end && !comment_ ? std::optional(start_) : std::nullopt;
    }

    std::optional<std::size_t> CommentOffset() const
    {
      return comment_ ? std::optional(commentAt_) : std::nullopt;
    }

  private:
    std::string_view text_;
    std::size_t at_ = 0;
    std::size_t start_ = 0;
    std::size_t stop_ = 0;
    std::size_t commentAt_ = 0;
    std::vector<char> quotes_;
    char quote_ = 0;
    bool comment_ = false;
    bool escaped_ = false;
  };

  /** Calls the visitor on each command, stopping when it returns true. */
  inline bool VisitWorkflowCommands(
    const WorkflowRun& run,
    const auto& accepts
  )
  {
    const std::string_view text = run.script.text;
    const auto visit = [&](std::span<const Word> words) {
      if (accepts(words)) {
        return true;
      }
      const auto child = std::ranges::find(run.subshells, words.front().begin, &WorkflowRun::invocation);
      return child != run.subshells.end() && VisitWorkflowCommands(*child, accepts);
    };
    for (const auto& script : run.commands) {
      const std::span<const Word> words = script.words;
      WorkflowCommandScan scan(text);
      for (std::size_t at = 0; at < words.size(); ++at) {
        const auto tail = words.subspan(at);
        const bool atStart = scan.AtStart(words[at].begin);
        auto suffix = scan;
        const auto inside = suffix.StartInside(words[at]);
        if (!atStart && !inside) {
          continue;
        }
        auto boundary = scan;
        if (inside) {
          boundary = suffix;
        }
        std::size_t size = 1;
        while (size < tail.size() && !boundary.Advance(tail[size].begin)) {
          ++size;
        }
        if (atStart && visit(tail.first(size))) {
          return true;
        }
        if (inside) {
          std::vector<Word> nested(tail.begin(), tail.begin() + static_cast<std::ptrdiff_t>(size));
          nested.front().begin = *inside;
          nested.front().text = text.substr(*inside, nested.front().end - *inside);
          if (visit(nested)) {
            return true;
          }
        }
      }
    }
    return false;
  }

  inline bool VisitWorkflowCommands(
    const WorkflowStep& step,
    const auto& accepts
  )
  {
    return step.run && VisitWorkflowCommands(*step.run, accepts);
  }

} // namespace architecture_check
