// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The shared input core stays free of the engine, of the window library and of each system.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#modules-of-the-game
#pragma once

#include "game-module-facts.h"

namespace architecture_check
{
  struct SharedInputIncludes
  {
    using Facts = GameModuleFacts;
    static constexpr std::string_view id = "shared-input-includes";
    static constexpr std::string_view file = "src/input/diagnostics/QueueDelay.h";
    static constexpr std::string_view other = "src/input/InputEvent.h src/moho/telemetry/PerformanceReading.h";

    static constexpr std::array breaches{
      PlantedBreach<GameModuleSample>{
        {file, "#include \"../../moho/telemetry/PerformanceReading.h\"", other},
        {file, 1, "PerformanceReading.h"}
      },
      PlantedBreach<GameModuleSample>{{file, "// one\n#include <SDL3/SDL.h>", other}, {file, 2, "SDL3/SDL.h"}},
      PlantedBreach<GameModuleSample>{{file, "#include <windows.h>", other}, {file, 1, "windows.h"}},
      PlantedBreach<GameModuleSample>{{file, "#include \"array\"", other}, {file, 1, "array"}},
      PlantedBreach<GameModuleSample>{{file, "#include \"../Missing.h\"", other}, {file, 1, "../Missing.h"}},
      PlantedBreach<GameModuleSample>{
        {file, "#include \"input/InputEvent.h\"", other},
        {file, 1, "input/InputEvent.h"}
      },
      PlantedBreach<GameModuleSample>{{file, "", other, {}, true}, {file, 1, "a link"}}
    };
    static constexpr std::array clean{
      GameModuleSample{file, "#include <array>", other},
      GameModuleSample{file, "#include \"../InputEvent.h\"", other},
      GameModuleSample{file, "// #include <SDL3/SDL.h>", other},
      GameModuleSample{"src/platform/Shell.cpp", "#include <SDL3/SDL.h>", other}
    };

    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
