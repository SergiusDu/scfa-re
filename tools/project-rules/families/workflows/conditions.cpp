// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Tries a condition with every value that it can tell apart.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#conditions-of-workflows

#include "conditions.h"

#include <array>
#include <optional>
#include <utility>

namespace architecture_check
{
  namespace
  {
    using Question = std::function<bool(const WorkflowExpression&)>;

    /** `null`, `false`, 0 and an empty text are the same to a condition. */
    constexpr std::size_t kEmpty = 0;

    /** Something whose value is not known, with the values that make a difference. */
    struct Unknown
    {
      std::vector<std::string> texts{}; ///< those that it is compared with
      std::vector<std::size_t> open{};  ///< kEmpty, the place of a text plus one, or one more for any other value
      std::size_t now = 0;              ///< the place in `open`

      std::size_t Of(
        std::string_view text
      ) const
      {
        return static_cast<std::size_t>(std::ranges::find(texts, AsciiLower(text)) - texts.begin()) + 1;
      }

      std::size_t Value() const
      {
        return open[now];
      }
    };

    class Trial
    {
    public:
      explicit Trial(
        const WorkflowExpression& condition,
        const Question* denied = nullptr
      )
        : condition_(condition)
        , denied_(denied)
      {
        Collect(condition);
        for (auto& [name, unknown] : unknowns_) {
          for (std::size_t value = kEmpty; value <= unknown.texts.size() + 1; ++value) {
            unknown.open.push_back(value);
          }
        }
      }

      void Fix(
        const WorkflowStart& start
      )
      {
        Keep("github.repository", kThisRepository, start.here);
        if (!start.event.empty()) {
          Keep("github.event_name", start.event, !start.otherEvent);
        }
        if (!start.allWell) {
          return;
        }
        for (auto& [name, unknown] : unknowns_) {
          if (name == "failure()" || name == "cancelled()") {
            unknown.open = {kEmpty};
          } else if (name == "success()") {
            std::erase(unknown.open, kEmpty);
          } else if (name.starts_with("needs.") && name.ends_with(".result")) {
            Keep(name, "success", true);
          }
        }
      }

      /** The answer to each set of values, always in the same order. Nothing when there are too many to try. */
      std::optional<std::vector<bool>> Answers()
      {
        constexpr std::size_t most = std::size_t{1} << 16;
        std::size_t all = 1;
        for (const auto& [name, unknown] : unknowns_) {
          all *= unknown.open.size();
          if (all > most) {
            return std::nullopt;
          }
        }
        std::vector<bool> answers;
        answers.reserve(all);
        do {
          answers.push_back(Holds(condition_));
        } while (Next());
        return answers;
      }

    private:
      static bool IsUnknown(
        const WorkflowExpression& value
      )
      {
        return value.kind == ExpressionKind::Reference || value.kind == ExpressionKind::Part ||
          (value.kind == ExpressionKind::Call && value.text != "always");
      }

      /** The unknown and the text of `github.ref == 'x'`, in either order. */
      static std::pair<const WorkflowExpression*, const WorkflowExpression*> ComparedText(
        const WorkflowExpression& equality
      )
      {
        const auto& left = equality.of[0];
        const auto& right = equality.of[1];
        if (IsUnknown(left) && right.kind == ExpressionKind::Text) {
          return {&left, &right};
        }
        if (IsUnknown(right) && left.kind == ExpressionKind::Text) {
          return {&right, &left};
        }
        return {};
      }

      static std::string Asked(
        const WorkflowExpression& comparison
      )
      {
        // `!=` is the same question as `==`, with the other answer.
        auto asked = comparison;
        if (asked.kind == ExpressionKind::Unequal) {
          asked.kind = ExpressionKind::Equal;
          asked.text = "==";
        }
        return Spelled(asked);
      }

      void Collect(
        const WorkflowExpression& condition
      )
      {
        switch (condition.kind) {
        case ExpressionKind::Not:
        case ExpressionKind::And:
        case ExpressionKind::Or:
          for (const auto& operand : condition.of) {
            Collect(operand);
          }
          break;
        case ExpressionKind::Equal:
        case ExpressionKind::Unequal:
          if (const auto [value, text] = ComparedText(condition); value) {
            auto& unknown = unknowns_[Spelled(*value)];
            auto lower = AsciiLower(text->text);
            if (!lower.empty() && !std::ranges::contains(unknown.texts, lower)) {
              unknown.texts.push_back(std::move(lower));
            }
            break;
          }
          [[fallthrough]];
        case ExpressionKind::Order:
          unknowns_.try_emplace(Asked(condition));
          break;
        case ExpressionKind::Number:
        case ExpressionKind::Reference:
        case ExpressionKind::Part:
          unknowns_.try_emplace(Spelled(condition));
          break;
        case ExpressionKind::Call:
          if (IsUnknown(condition)) {
            unknowns_.try_emplace(Spelled(condition));
          }
          break;
        case ExpressionKind::Text:
        case ExpressionKind::Constant:
          break;
        }
      }

      bool Holds(
        const WorkflowExpression& condition
      ) const
      {
        if (denied_ && (*denied_)(condition)) {
          return false;
        }
        const auto holds = [&](const WorkflowExpression& operand) {
          return Holds(operand);
        };
        switch (condition.kind) {
        case ExpressionKind::Not:
          return !Holds(condition.of[0]);
        case ExpressionKind::And:
          return std::ranges::all_of(condition.of, holds);
        case ExpressionKind::Or:
          return std::ranges::any_of(condition.of, holds);
        case ExpressionKind::Equal:
        case ExpressionKind::Unequal: {
          bool equal = false;
          if (const auto [value, text] = ComparedText(condition); value) {
            const auto& unknown = unknowns_.at(Spelled(*value));
            equal = unknown.Value() == (text->text.empty() ? kEmpty : unknown.Of(text->text));
          } else {
            equal = unknowns_.at(Asked(condition)).Value() != kEmpty;
          }
          return equal == (condition.kind == ExpressionKind::Equal);
        }
        case ExpressionKind::Order:
          return unknowns_.at(Asked(condition)).Value() != kEmpty;
        case ExpressionKind::Text:
          return !condition.text.empty();
        case ExpressionKind::Constant:
          return condition.text == "true";
        case ExpressionKind::Call:
          if (!IsUnknown(condition)) {
            return true;
          }
          [[fallthrough]];
        case ExpressionKind::Number:
        case ExpressionKind::Reference:
        case ExpressionKind::Part:
          return unknowns_.at(Spelled(condition)).Value() != kEmpty;
        }
        return true;
      }

      /** Leaves the unknown the value `text` alone, or every other one that is not empty. */
      void Keep(
        std::string_view name,
        std::string_view text,
        bool only
      )
      {
        const auto found = unknowns_.find(name);
        if (found == unknowns_.end()) {
          return;
        }
        auto& unknown = found->second;
        const auto place = unknown.Of(text); // that of any other value when the condition does not name it
        const bool named = place <= unknown.texts.size();
        std::erase_if(unknown.open, [&](const std::size_t value) {
          return value == kEmpty || (only ? value != place : named && value == place);
        });
      }

      bool Next()
      {
        for (auto& [name, unknown] : unknowns_) {
          if (++unknown.now < unknown.open.size()) {
            return true;
          }
          unknown.now = 0;
        }
        return false;
      }

      const WorkflowExpression& condition_;
      const Question* denied_;
      std::map<std::string, Unknown, std::less<>> unknowns_;
    };
  } // namespace

  ConditionResult ResultOf(
    const WorkflowExpression& condition,
    const WorkflowStart& start
  )
  {
    Trial trial(condition);
    trial.Fix(start);
    const auto answers = trial.Answers();
    return {!answers || std::ranges::contains(*answers, true), !answers || std::ranges::contains(*answers, false)};
  }

  bool AnswersAlike(
    const WorkflowExpression& condition,
    const WorkflowStart& one,
    const WorkflowStart& other
  )
  {
    Trial first(condition);
    first.Fix(one);
    Trial second(condition);
    second.Fix(other);
    const auto answers = first.Answers();
    return answers && answers == second.Answers();
  }

  bool Requires(
    const WorkflowExpression& condition,
    const std::function<bool(const WorkflowExpression&)>& question
  )
  {
    const auto answers = Trial(condition, &question).Answers();
    return answers && !std::ranges::contains(*answers, true);
  }

  bool IsStatusCall(
    const WorkflowExpression& call
  )
  {
    constexpr std::array<std::string_view, 4> names{"always", "cancelled", "failure", "success"};
    return call.kind == ExpressionKind::Call && std::ranges::contains(names, call.text);
  }
} // namespace architecture_check
