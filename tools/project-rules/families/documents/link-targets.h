// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Each link of a page leads to a file of the project and to a heading that is there.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#document-rules
#pragma once

#include "page-inputs.h"

#include <array>

namespace architecture_check
{
  struct DocumentLinkTarget
  {
    using Facts = DocumentTree;
    static constexpr std::string_view id = "guide-link-target";
    static constexpr std::string_view path = "tools/README.md";
    static constexpr std::array<DocumentSource, 1> others{{{"docs/README.md", "# Guides\n\n## Build\n\n## Build\n"}}};
    static constexpr std::array<PlantedBreach<DocumentSample>, 10> breaches{{
      {{{path, "[a](../docs/GONE.md)\n"}, others}, {path, 1, "a link to nothing"}},
      {{{path, "[a](../docs/readme.md)\n"}, others}, {path, 1, "a link to nothing"}}, // Windows would open it
      {{{path, "![](../docs/gone.png)\n"}, others}, {path, 1, "a link to nothing"}},
      {{{path, "[`a`](<gone.md>)\n"}, others}, {path, 1, "a link to nothing"}},
      {{{path, "[a]\n\n[a]: gone.md\n"}, others}, {path, 1, "a link to nothing"}},
      {{{path, "<img src=\"gone.png\">\n"}, others}, {path, 1, "a link to nothing"}},
      {{{path, "[a](https://github.com/Draiget/scfa-re/blob/master/docs/GONE.md)\n"}, others},
       {path, 1, "a link to nothing"}},
      {{{path, "[a](#gone)\n"}, others}, {path, 1, "a heading that is not there"}},
      {{{path, "[a](../docs/README.md#gone)\n"}, others}, {path, 1, "a heading that is not there"}},
      {{{path, "[a](https://github.com/Draiget/scfa-re/blob/master/docs/README.md#gone)\n"}, others},
       {path, 1, "a heading that is not there"}},
    }};
    static constexpr std::array<DocumentSample, 6> clean{{
      {{path, "[a](../docs/README.md#build-1) and [b](../docs)\n"}, others},
      {{path, "[a](https://github.com/Draiget/scfa-re/blob/master/docs/README.md#build)\n"}, others},
      {{path, "[a](https://example.org/gone.md) and [b](mailto:a@example.org)\n"}, others},
      {{path, "# Tools\n\n[a](#tools), <a id=\"here\"></a> and [b](#here)\n"}, others},
      {{path, "```\n[a](gone.md)\n```\n"}, others},
      {{path, "<img src=\"../docs/README.md\">\n"}, others},
    }};
    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
