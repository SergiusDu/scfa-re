// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Refuses a checkout whose refusals no longer forbid a way round, or that no longer compares its exceptions.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code
#include "no-way-round.h"

namespace architecture_check
{
  namespace
  {
    /** How <function> of <commands> calls <called>: with nothing said when it does so each time. */
    std::string WhyNotEachTime(
      const std::vector<Command>& commands,
      const std::string_view function,
      const std::string_view called
    )
    {
      int conditions = 0;
      bool left = false;
      std::string why = std::string(function) + " no longer calls " + std::string(called);
      for (const auto& command : commands) {
        if (command.function != function) {
          continue;
        }
        if (command.name == "if" || command.name == "foreach" || command.name == "while" || command.name == "block") {
          ++conditions;
        } else if (
          command.name == "endif" || command.name == "endforeach" || command.name == "endwhile" ||
          command.name == "endblock"
        ) {
          --conditions;
        } else if (command.name == "return" && function == "scfa_ask_rules") {
          left = true;
        } else if (command.name == called) {
          if (conditions == 0 && !left) {
            return {};
          }
          why = std::string(function) + " calls " + std::string(called) + " only under a condition";
        }
      }
      return why;
    }
  } // namespace

  void NoWayRound::Judge(
    const Facts& input,
    Faults& faults
  )
  {
    const auto refuse = [&](const std::string& file, const std::string& found, const std::string& next) {
      faults.push_back({std::string(id), file, 1, "ban", found, next});
    };
    const auto says = [&](const char* file, const std::string_view words) {
      const auto text = input.tree.texts.find(file);
      if (text == input.tree.texts.end()) {
        refuse(file, "the guarded file is missing or renamed", "Restore the file at this path");
      } else if (!text->second.contains(words)) {
        refuse(
          file,
          "it prints a refusal without the ban",
          "Print the words of tools/architecture-guard/core/ban-on-going-round.h again"
        );
      }
    };
    says(fault, kNoWayRound);
    for (const auto* const file : {tests, build, page, exceptions}) {
      says(file, "kNoWayRound)");
    }
    if (const auto commands = input.tree.commands.find(asks); commands != input.tree.commands.end()) {
      for (const auto& [function, called] :
           {std::pair{"scfa_ask_rules", "scfa_refuse_exceptions_for_new_code"},
            std::pair{"scfa_judge_files", "scfa_ask_rules"}}) {
        if (const auto why = WhyNotEachTime(commands->second, function, called); !why.empty()) {
          refuse(asks, why, "Call it each time, before anything can leave the function");
        }
      }
    } else {
      refuse(asks, "the guarded file is missing or renamed", "Restore the file at this path");
    }
  }
} // namespace architecture_check
