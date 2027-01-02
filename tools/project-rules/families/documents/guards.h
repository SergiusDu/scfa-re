// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Document guard references and their required planted tests.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "page-inputs.h"

#include <array>

namespace architecture_check
{
  struct DocumentGuard
  {
    using Facts = DocumentTree;
    static constexpr std::string_view id = "guide-rule-guard";
    static constexpr std::string_view path = "docs/rules/a-warning-stops-the-build.md";
    static constexpr auto page =
      "# A warning stops the build\n\n## Guard\n\n[`Build.Runs`](../../tests/launch/Fixture.cpp)\n";
    static constexpr std::array<DocumentSource, 1> guard{{
      {"tests/launch/Fixture.cpp", "TEST(Build, Runs) { Use(\"docs/rules/a-warning-stops-the-build.md\"); }"},
    }};
    static constexpr std::array<DocumentSource, 1> silent{{
      {"tests/launch/Fixture.cpp", "TEST(Build, Runs) { // docs/rules/a-warning-stops-the-build.md\n}"},
    }};
    static constexpr std::array<ExpectedFault, 1> missingReference{{{path, 2, "no message of its guards names it"}}};
    static constexpr std::array<PlantedBreach<DocumentSample>, 4> breaches{{
      {{{path, "# A warning stops the build\n\n## Guard\n\n[`Build.Gone`](../../tests/launch/Fixture.cpp)\n"}, guard},
       {path, 5, "its guard is not there"},
       missingReference},
      {{{path, "# A warning stops the build\n\n## Guard\n\n[`Build.Runs`](../../tests/launch/Gone.cpp)\n"}, guard},
       {path, 5, "its guard is not there"},
       missingReference},
      {{{path, "# A warning stops the build\n\n## Guard\n\nThe reviewer.\n"}}, {path, 2, "links no guard"}},
      {{{path, page}, silent}, {path, 2, "no message of its guards names it"}},
    }};
    static constexpr std::array clean{DocumentSample{{path, page}, guard}};
    static void Judge(const Facts& tree, Faults& faults);
  };

  struct LegacyTestPlant
  {
    using Facts = DocumentTree;
    static constexpr std::string_view id = "guide-test-plant";
    static constexpr std::string_view path = "tests/launch/Fixture.cpp";
    static constexpr std::array<PlantedBreach<DocumentSample>, 1> breaches{{
      {{{path, "TEST(Build, IsNew) { ExpectKept(New); }\n"}}, {path, 1, "IsNew plants no fault"}},
    }};
    static constexpr std::array<DocumentSample, 1> clean{{
      {{path, "TEST(Build, IsNew) { ExpectKept(New); }\nTEST(Build, IsNew_FindsOne) { ExpectFound(New); }\n"}},
    }};
    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
