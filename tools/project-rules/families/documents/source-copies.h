// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// No page repeats a list that a file of the build holds: the presets, the switches or the test programs.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#document-rules
#pragma once

#include "page-inputs.h"

#include <array>

namespace architecture_check
{
  struct DocumentSourceCopy
  {
    using Facts = DocumentTree;
    static constexpr std::string_view id = "guide-source-copy";
    static constexpr std::string_view path = "docs/guide.md";
    static constexpr std::array<DocumentSource, 3> sources{{
      {"CMakePresets.json", R"({"configurePresets": [{"name": "one"}, {"name": "two"}, {"name": "three"}]})"},
      {"cmake/settings/modes.cmake",
       "scfa_switch(A SCFA_A \"a\")\nscfa_switch(B SCFA_B \"b\")\nscfa_switch(C SCFA_C \"c\")\n"},
      {"tests/CMakeLists.txt",
       "add_executable(scfa_a_tests a.cpp)\nscfa_test(b SOURCES b.cpp)\n"
       "scfa_test(c_rows PROGRAM scfa_c_tests SOURCES c.cpp)\n"},
    }};
    static constexpr std::array<PlantedBreach<DocumentSample>, 5> breaches{{
      {{{path, "Build `one`, `two` or three.\n"}, sources}, {path, 1, "a copy of the presets"}},
      {{{path, "# A guide\n\n| `one` | x |\n|---|---|\n| two | x |\n| `three` | x |\n"}, sources},
       {path, 3, "a copy of the presets"}},
      {{{path, "- `SCFA_A`\n- SCFA_B\n- `SCFA_C`\n"}, sources}, {path, 1, "a copy of the switches"}},
      {{{path, "Run scfa_a_tests, scfa_b_tests\nand `scfa_c_tests`.\n"}, sources},
       {path, 1, "a copy of the test programs"}},
      {{{path, "Fine.\n\nBuild one, [`here`](https://example.org), two\nor three.\n"}, sources},
       {path, 3, "a copy of the presets"}},
    }};
    static constexpr std::array<DocumentSample, 6> clean{{
      {{path, "It has `one` and two, and again one.\n"}, sources},
      {{path, "It has one and two.\n\nThen three.\n"}, sources},
      {{path, "[one](https://example.org), [`two`](https://example.org) and three\n"}, sources},
      {{path, "```\none two three\n```\n"}, sources},
      {{path, "Type `build one`, `build two` or `build three`.\n"}, sources},
      {{"docs/changelog/day.md", "It had one, two and three.\n"}, sources},
    }};
    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
