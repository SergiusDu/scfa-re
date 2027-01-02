// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Names and titles of rules, and their place in the contributing guide.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#document-rules
#pragma once

#include "page-inputs.h"

#include <array>

namespace architecture_check
{
  struct DocumentRuleName
  {
    using Facts = DocumentTree;
    static constexpr std::string_view id = "guide-rule-name";
    static constexpr std::string_view path = "docs/rules/a-warning-stops-the-build.md";
    static constexpr std::string_view title = "# A warning stops the build\n";
    static constexpr std::array<DocumentSource, 1> index{{
      {kContributingDoc, "[A warning stops the build](docs/rules/a-warning-stops-the-build.md)\n"},
    }};
    static constexpr std::array<DocumentSource, 1> numberedIndex{{
      {kContributingDoc, "[A warning stops 7 builds](docs/rules/a-warning-stops-7-builds.md)\n"},
    }};
    static constexpr std::array<DocumentSource, 1> shortIndex{{
      {kContributingDoc, "[A warning stops](docs/rules/a-warning-stops.md)\n"},
    }};
    static constexpr std::array<DocumentSource, 1> upperIndex{{
      {kContributingDoc, "[A warning stops the build](docs/rules/A-warning-stops-the-build.md)\n"},
    }};
    static constexpr std::array<ExpectedFault, 1> upperTitle{{
      {"docs/rules/A-warning-stops-the-build.md", 1, "its title is not its name"},
    }};
    static constexpr std::array<DocumentSource, 1> drawerIndex{{
      {kContributingDoc, "[A build has general guidelines](docs/rules/a-build-has-general-guidelines.md)\n"},
    }};
    static constexpr std::array<DocumentSource, 1> verblessIndex{{
      {kContributingDoc, "[Warnings in the build](docs/rules/warnings-in-the-build.md)\n"},
    }};
    static constexpr std::array<PlantedBreach<DocumentSample>, 7> breaches{{
      {{{"docs/rules/a-warning-stops-7-builds.md", "# A warning stops 7 builds\n"}, numberedIndex},
       {"docs/rules/a-warning-stops-7-builds.md", 1, "small letters"}},
      {{{"docs/rules/A-warning-stops-the-build.md", title}, upperIndex},
       {"docs/rules/A-warning-stops-the-build.md", 1, "small letters"},
       upperTitle},
      {{{"docs/rules/a-warning-stops.md", "# A warning stops\n"}, shortIndex},
       {"docs/rules/a-warning-stops.md", 1, "fewer than four words"}},
      {{{"docs/rules/a-build-has-general-guidelines.md", "# A build has general guidelines\n"}, drawerIndex},
       {"docs/rules/a-build-has-general-guidelines.md", 1, "a drawer"}},
      {{{"docs/rules/warnings-in-the-build.md", "# Warnings in the build\n"}, verblessIndex},
       {"docs/rules/warnings-in-the-build.md", 1, "no verb"}},
      {{{path, "# Another title\n"}, index}, {path, 1, "its title is not its name"}},
      {{{path, title}}, {path, 1, "has no link to it"}},
    }};
    static constexpr std::array clean{DocumentSample{{path, title}, index}};
    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
