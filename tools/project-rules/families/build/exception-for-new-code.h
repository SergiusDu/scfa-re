// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Refuses an exception for code that is younger than the check.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code
#pragma once

#include "../../core/evaluation.h"
#include "../../facts/names-before-a-move.h"

namespace architecture_check
{
  struct ExceptionForNewCode
  {
    using Facts = ExceptionHistory;
    static constexpr std::string_view id = "exception-for-new-code";
    static constexpr std::string_view scope = "every list of exceptions against the state before the change";
    static constexpr auto kList = "cmake/settings/exceptions.cmake";

    struct Sample
    {
      std::string_view change;

      void Check(
        const auto& visit
      ) const
      {
        const ExceptionKey old{"old-rule", "cmake/old.cmake", "work"};
        ExceptionHistory history;
        history.before[old] = {2, kList, 1};
        history.now = history.before;
        history.rulesBefore = {"old-rule"};
        auto& now = history.now;
        const auto allow = [&](const char* rule, const char* file, const char* use, long most) {
          now[{rule, file, use}] = {most, kList, 1};
        };
        if (change == "a new row") {
          history.change.young = {"cmake/new.cmake"};
          allow("old-rule", "cmake/new.cmake", "work", 1);
        } else if (change == "an old file") {
          allow("old-rule", "cmake/other.cmake", "work", 1);
        } else if (change == "another use") {
          allow("old-rule", "cmake/old.cmake", "guard", 1);
        } else if (change == "a higher count") {
          now[old].most = 3;
        } else if (change == "no count any more") {
          now[old].most.reset();
        } else if (change == "an exchange") {
          now.clear();
          allow("old-rule", "cmake/new.cmake", "work", 2);
        } else if (change == "a move that allows more") {
          now.clear();
          history.change.movedFrom["cmake/new.cmake"] = "cmake/old.cmake";
          allow("old-rule", "cmake/new.cmake", "work", 3);
        } else if (change == "a move") {
          now.clear();
          history.change.movedFrom["cmake/new.cmake"] = "cmake/old.cmake";
          allow("old-rule", "cmake/new.cmake", "work", 2);
        } else if (change.contains("neighbour")) {
          // The rules on names write both files of a pair without their ending.
          now.clear();
          history.before = {{{"old-rule", "cmake/work", "tools/old/work"}, {1, kList, 1}}};
          if (change == "a moved neighbour that allows more") {
            allow("old-rule", "cmake/work", "tools/new/work", 2);
          } else {
            allow("old-rule", "cmake/work", "tools/new/work", 1);
          }
          if (change == "a moved neighbour whose old row stays") {
            allow("old-rule", "cmake/work", "tools/old/work", 1);
          }
          std::set<std::string> files{"tools/new/work.cpp", "tools/new/work.h"};
          if (change == "a neighbour that was not there") {
            history.change.young = {"tools/new/work.cpp"};
          } else {
            history.change.movedFrom["tools/new/work.cpp"] = "tools/old/work.cpp";
            history.change.movedFrom["tools/new/work.h"] =
              change == "a neighbour from two places" ? "tools/other/work.h" : "tools/old/work.h";
          }
          if (change == "a neighbour with a file that stayed") {
            files.insert("tools/old/work.inl");
          }
          history.change.pathsBefore = PathsBeforeMove(history.change, files);
        } else if (change == "less") {
          now[old].most = 1;
        } else if (change.starts_with("a new rule")) {
          allow("new-rule", "cmake/old.cmake", "work", 1);
          if (change == "a new rule, a new file") {
            history.change.young = {"cmake/old.cmake"};
          }
          if (change != "a new rule, old code") {
            history.excused.push_back({"new-rule", "cmake/old.cmake", 7, "work", "", ""});
          }
        }
        visit(history);
      }
    };

    static constexpr std::array breaches{
      PlantedBreach<Sample>{{"a new row"}, {kList, 1, "a new exception"}},
      PlantedBreach<Sample>{{"an old file"}, {kList, 1, "a new exception"}},
      PlantedBreach<Sample>{{"another use"}, {kList, 1, "a new exception"}},
      PlantedBreach<Sample>{{"a higher count"}, {kList, 1, "allows more"}},
      PlantedBreach<Sample>{{"no count any more"}, {kList, 1, "allows more"}},
      PlantedBreach<Sample>{{"an exchange"}, {kList, 1, "a new exception"}},
      PlantedBreach<Sample>{{"a move that allows more"}, {kList, 1, "allows more"}},
      PlantedBreach<Sample>{{"a neighbour that was not there"}, {kList, 1, "a new exception"}},
      PlantedBreach<Sample>{{"a neighbour from two places"}, {kList, 1, "a new exception"}},
      PlantedBreach<Sample>{{"a neighbour with a file that stayed"}, {kList, 1, "a new exception"}},
      PlantedBreach<Sample>{{"a moved neighbour whose old row stays"}, {kList, 1, "a new exception"}},
      PlantedBreach<Sample>{{"a moved neighbour that allows more"}, {kList, 1, "allows more"}},
      PlantedBreach<Sample>{{"a new rule, a new file"}, {"cmake/old.cmake", 7, "younger than the check"}},
      PlantedBreach<Sample>{{"a new rule, a new line"}, {"cmake/old.cmake", 7, "younger than the check"}}
    };
    static constexpr std::array
      clean{Sample{""}, Sample{"less"}, Sample{"a move"}, Sample{"a moved neighbour"}, Sample{"a new rule, old code"}};

    static void Judge(const Facts& history, Faults& faults);
  };

  using ExceptionHistoryRules = RuleList<TreeRule<ExceptionForNewCode>>;
} // namespace architecture_check
