// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The game's telemetry records, its panel shows, its analysis reads files: none reaches into another.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#modules-of-the-game
#pragma once

#include "game-module-facts.h"

namespace architecture_check
{
  struct TelemetryIncludes
  {
    using Facts = GameModuleFacts;
    static constexpr std::string_view id = "telemetry-includes";
    static constexpr std::string_view recorder = "src/moho/telemetry/Capture.cpp";
    static constexpr std::string_view panel = "src/moho/render/PerformancePanel.cpp";
    static constexpr std::string_view analysis = "tools/performance/Recording.cpp";
    static constexpr std::string_view port =
      "scfa_telemetry_port(src/moho/render/PerformancePanel.cpp src/moho/telemetry/Capture.h)";
    static constexpr std::string_view shared = "scfa_telemetry_analysis_header(src/online/Json.h)";

    static constexpr std::array breaches{
      PlantedBreach<GameModuleSample>{
        {recorder, "#include \"../render/PerformancePanel.h\""},
        {recorder, 1, "PerformancePanel.h"}
      },
      PlantedBreach<GameModuleSample>{{recorder, "#include \"moho/ui/Griff.h\""}, {recorder, 1, "moho/ui/Griff.h"}},
      PlantedBreach<GameModuleSample>{
        {recorder, "#include \"../../../tools/performance/Recording.h\""},
        {recorder, 1, "Recording.h"}
      },
      PlantedBreach<GameModuleSample>{
        {"src/moho/sim/CWldSession.cpp", "#include \"../telemetry/Capture.h\""},
        {"src/moho/sim/CWldSession.cpp", 1, "Capture.h"}
      },
      PlantedBreach<GameModuleSample>{
        {analysis, "#include \"moho/sim/CWldSession.h\"", "src/moho/sim/CWldSession.h"},
        {analysis, 1, "CWldSession.h"}
      },
      PlantedBreach<GameModuleSample>{
        {panel,
         "#include \"moho/telemetry/Capture.h\"\n#include \"moho/telemetry/Ring.h\"",
         "src/moho/telemetry/Capture.h",
         port},
        {panel, 2, "Ring.h"}
      },
      PlantedBreach<GameModuleSample>{
        {panel, "", "src/moho/telemetry/Capture.h", port},
        {kTelemetryPorts, 1, "nothing there includes"}
      },
      PlantedBreach<GameModuleSample>{
        {analysis, "", "src/online/Json.h", shared},
        {kTelemetryPorts, 1, "src/online/Json.h"}
      }
    };
    static constexpr std::array clean{
      GameModuleSample{panel, "#include \"moho/telemetry/Capture.h\"", "src/moho/telemetry/Capture.h", port},
      GameModuleSample{recorder, "#include \"Ring.h\"\n#include <array>", "src/moho/telemetry/Ring.h"},
      GameModuleSample{analysis, "#include \"online/Json.h\"\n#include <map>", "src/online/Json.h", shared},
      GameModuleSample{"src/moho/sim/CWldSession.cpp", "// #include \"../telemetry/Capture.h\""},
      // Before the telemetry is there, its rows wait for it.
      GameModuleSample{panel, "", {}, port}
    };

    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
