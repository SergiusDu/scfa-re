// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// The length, sections and references of a rule page.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#document-rules
#pragma once

#include "page-inputs.h"

#include <array>

namespace architecture_check
{
  struct RuleDocumentShape
  {
    using Facts = DocumentTree;
    static constexpr std::string_view id = "guide-rule-shape";
    static constexpr std::string_view path = "docs/rules/a-warning-stops-the-build.md";
    static constexpr auto page = "# A warning stops the build\n\n> A warning stops the build.\n\n"
                                 "## Why\n\n## How\n\n## Example\n\n## Guard\n\n## Exception\n\n";
    static constexpr auto noQuote = "# A warning stops the build\n\nA warning stops the build.\n\n"
                                    "## Why\n\n## How\n\n## Example\n\n## Guard\n\n## Exception\n\n";
    static constexpr auto wrongParts = "# A warning stops the build\n\n> A warning stops the build.\n\n"
                                       "## Because\n\n## How\n\n## Example\n\n## Guard\n\n## Exception\n\n";
    static constexpr auto version =
      "# A warning stops the build\n\n> A warning stops the build.\n\n"
      "## Why\n\n## How\n\n## Example\n\n## Guard\n\n## Exception\n\nCorrect the code for clang 18.\n";
    static constexpr auto numericVersion =
      "# A warning stops the build\n\n> A warning stops the build.\n\n"
      "## Why\n\n## How\n\n## Example\n\n## Guard\n\n## Exception\n\nCorrect the code for 22.1.7.\n";
    static constexpr auto wrongLevel = "# A warning stops the build\n\n> A warning stops the build.\n\n"
                                       "## Why\n\n## How\n\n## Example\n\n## Guard\n\n### Exception\n\n";
    static constexpr auto bareFolder =
      "# A warning stops the build\n\n> A warning stops the build.\n\n"
      "## Why\n\n## How\n\n## Example\n\n## Guard\n\n## Exception\n\nCorrect the code, as in tests/launch.\n";
    static constexpr auto bareFile =
      "# A warning stops the build\n\n> A warning stops the build.\n\n"
      "## Why\n\n## How\n\n## Example\n\n## Guard\n\n## Exception\n\nCorrect the code, as in CMakePresets.json.\n";
    static constexpr auto longPage = [] {
      std::array<char, 2401> text{};
      text.fill('x');
      auto out = text.begin();
      for (char c : std::string_view(page)) {
        *out++ = c;
      }
      return text;
    }();
    static constexpr std::array<DocumentSource, 2> paths{{{"tests/launch/Fixture.cpp", ""}, {"CMakePresets.json", ""}}};
    static constexpr std::array<PlantedBreach<DocumentSample>, 8> breaches{{
      {{{path, {longPage.data(), longPage.size()}}}, {path, 1, "bytes, more than"}},
      {{{path, noQuote}}, {path, 3, "the rule itself is no quote"}},
      {{{path, wrongParts}}, {path, 1, "its parts are not"}},
      {{{path, wrongLevel}}, {path, 1, "its parts are not"}},
      {{{path, version}}, {path, 15, "a version: clang 18"}},
      {{{path, numericVersion}}, {path, 15, "a version: 22.1.7"}},
      {{{path, bareFolder}, paths}, {path, 15, "a path without a link: tests/launch"}},
      {{{path, bareFile}, paths}, {path, 15, "a path without a link: CMakePresets.json"}},
    }};
    static constexpr std::array clean{DocumentSample{{path, page}}};
    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
