// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The build policy's rule list and exceptions.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "checks.h"
#include "no-way-round.h"
#include "property-owner.h"
#include "text-rules.h"
#include "uses.h"
#include "../../core/excused-findings.h"

namespace architecture_check
{
  inline const ExceptionPolicy kBuildExceptions{
    "exception-needless",
    "cmake/settings/exceptions.cmake",
    "cmake/settings/rules.cmake",
    {"exception-needless",
     "exception-for-new-code",
     "rule-coverage",
     "rule-untested",
     "include-capitals",
     "shared-input-includes",
     "native-input-owner",
     "telemetry-includes"},
    {"layer-upwards",
     "call-upwards",
     "target-upwards",
     "path-computed",
     "dispatch-computed",
     "file-owner",
     "global-owner",
     "source-place",
     "name-duplicate",
     "name-neighbour-prefix",
     "name-empty-word"},
    {"form-head", "form-name"},
    {{"form-kind", "guard"}}
  };

  inline Faults ReviewBuildExceptions(
    const Rows& rows,
    const std::string_view today,
    Evaluation& verdict
  )
  {
    return ReviewExceptions(
      rows.exceptions, rows.rules, kBuildExceptions, [&](const BuildException& row, const auto& wrong) {
      if (
        (row.rule == "name-duplicate" || row.rule == "name-neighbour-prefix" || row.rule == "name-empty-word") &&
        (row.files.size() != 1 || row.uses.size() != 1 || row.uses.begin()->second != 1 || !row.until.empty())
      ) {
        wrong(
          "a naming exception must name one path and one existing conflict",
          "Use one FILE and one USES operand with count 1"
        );
        return false;
      }
      if (row.rule == "file-owner" && std::ranges::find(rows.layers, row.layer) == rows.layers.end()) {
        wrong("no LAYER answers for these files", "Name one of the rows scfa_layer");
        return false;
      }
      return true;
    }, today, verdict
    );
  }

  struct ExceptionReview
  {
    using Scope = TreeScope;
    Faults faults;
  };

  struct ExceptionSample
  {
    std::string_view row;
  };

  struct ExceptionNeedless
  {
    using Facts = ExceptionReview;
    using AfterExceptions = void;
    static constexpr std::string_view id = "exception-needless";
    static constexpr std::string_view scope = "exception rows and the findings they name";
    static constexpr std::array breaches{
      PlantedBreach<ExceptionSample>{
        {"scfa_exception(layer-upwards FILE cmake/base/planted.cmake USES include "
         "BECAUSE \"it hides an upward link\" ENDS \"when the link moves\")"},
        {kExceptions, 1, "needs an operand or count"}
      },
      PlantedBreach<ExceptionSample>{
        {"scfa_exception(layer-upwards FILE cmake/base/planted.cmake USES include=1 "
         "BECAUSE \"it hides an upward link\" ENDS \"when the link moves\" UNTIL 2099-02-29)"},
        {kExceptions, 1, "not a calendar date"}
      },
      PlantedBreach<ExceptionSample>{
        {"scfa_exception(layer-upwards FILE cmake/ BECAUSE \"it hides an upward link\" ENDS \"when the link moves\")"},
        {kExceptions, 1, "cannot be turned off"}
      },
      PlantedBreach<ExceptionSample>{
        {"scfa_exception(layer-upwards BECAUSE \"it hides an upward link\" ENDS \"when the link moves\" UNTIL "
         "2099-12-31)"},
        {kExceptions, 1, "cannot be turned off"}
      }
    };
    static constexpr std::array clean{ExceptionSample{""}};
    static void Judge(
      const Facts& review,
      Faults& faults
    )
    {
      faults.append_range(review.faults);
    }
  };

  using BuildRules = RuleList<
    TreeRule<FileOwner>,
    TreeRule<SourcePlace>,
    TreeRule<PathComputed>,
    TreeRule<LayerUpwards>,
    TreeRule<CallUpwards>,
    TreeRule<TargetUpwards>,
    TreeRule<DispatchComputed>,
    TreeRule<GlobalOwner>,
    TreeRule<CMakeLeast>,
    FileRule<FileCheck<kWayPath, JudgeWay>>,
    FileRule<FileCheck<kWayFolder, JudgeWay>>,
    TreeRule<ContextCheck<kWayFlag, JudgeContextWay>>,
    FileRule<FileCheck<kWayLink, JudgeWay>>,
    FileRule<FileCheck<kWayEmpty, JudgeWay>>,
    FileRule<FileCheck<kWayFind, JudgeWay>>,
    FileRule<FileCheck<kWayMacro, JudgeWay>>,
    FileRule<FileCheck<kWayOption, JudgeWay>>,
    TreeRule<ContextCheck<kWayList, JudgeContextWay>>,
    FileRule<FileCheck<kWaySilence, JudgeWay>>,
    FileRule<FileCheck<kWaySkip, JudgeWay>>,
    FileRule<CheckRegex>,
    FileRule<ModeWarnings>,
    FileRule<FileCheck<kFormName, JudgeForm>>,
    FileRule<FileCheck<kFormHead, JudgeForm>>,
    TreeRule<ContextCheck<kFormKind, JudgeContextForm>>,
    TreeRule<ContextCheck<kFormConstant, JudgeContextForm>>,
    FileRule<FileCheck<kFormLength, JudgeForm>>,
    TreeRule<ContextCheck<kBareCommand, JudgeContextMarks>>,
    FileRule<FileCheck<kMarkMissing, JudgeMarks>>,
    FileRule<FileCheck<kMarkEmpty, JudgeMarks>>,
    FileRule<MarkPrivate>,
    FileRule<FileCheck<kProgramUnjudged, JudgeEnd>>,
    TreeRule<RuleUntested>,
    TreeRule<NoWayRound>,
    TreeRule<ExceptionNeedless>>;
} // namespace architecture_check
