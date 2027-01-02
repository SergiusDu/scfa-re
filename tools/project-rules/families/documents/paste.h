// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// A command that the guide asks a reader to paste runs as written.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#document-rules
#pragma once

#include "page-inputs.h"

#include <array>

namespace architecture_check
{
  struct PasteBlock
  {
    using Facts = GuideFile;
    static constexpr std::string_view id = "guide-paste-block";
    static constexpr std::string_view path = "docs/development/fixture.md";
    static constexpr std::array<PlantedBreach<DocumentSample>, 5> breaches{{
      {{{path, "```sh\nscfa health   # changes nothing\n```\n"}}, {path, 2, "a comment in a block"}},
      {{{path, "```sh\nscfa health # changes nothing\n```\n"}}, {path, 2, "a comment in a block"}},
      {{{path, "```sh\n   # your topic\n   git switch -c my-topic\n```\n"}}, {path, 2, "a comment in a block"}},
      {{{path, "```sh\n# the build\nbrew install cmake ninja\n```\n"}}, {path, 2, "a comment in a block"}},
      {{{path, "```sh\nsudo apt-get install -y git\ngit status\n```\n"}}, {path, 3, "a line behind `sudo`"}},
    }};
    static constexpr std::array<DocumentSample, 1> clean{{
      {{path, "```sh\nscfa health\nsudo apt-get install -y git\n```\n\n```bash\n# A script.\n```\n"}},
    }};
    static void Judge(const Facts& file, Faults& faults);
  };
} // namespace architecture_check
