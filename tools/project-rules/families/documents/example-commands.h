// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Commands and CTest filters used in worked examples in the guide.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "page-inputs.h"

#include <array>

namespace architecture_check
{
  struct GuideCommand
  {
    using Facts = DocumentTree;
    static constexpr std::string_view id = "guide-command";
    static constexpr std::string_view path = "docs/development/fixture.md";
    static constexpr std::array<DocumentSource, 4> sources{{
      {"cmake/launch/commands/test.cmake", ""},
      {"cmake/launch/commands/check.cmake", ""},
      {"cmake/launch/commands/clean.cmake", ""},
      {"tests/CMakeLists.txt", "add_test(NAME kept COMMAND app)\n"},
    }};
    static constexpr std::array<PlantedBreach<DocumentSample>, 4> breaches{{
      {{{path, "Use `scfa vanished`.\n"}, sources}, {path, 1, "names `vanished`"}},
      {{{path, "Use `scfa check vanished`.\n"}, sources}, {path, 1, "names `check vanished`"}},
      {{{path, "Use `scfa clean old`.\n"}, sources}, {path, 1, "names `clean old`"}},
      {{{path, "Use `scfa test -R vanished`.\n"}, sources}, {path, 1, "names `test -R vanished`"}},
    }};
    static constexpr std::array<DocumentSample, 1> clean{{
      {{path, "Use `scfa help test` or `scfa test -R kept`.\n"}, sources},
    }};
    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
