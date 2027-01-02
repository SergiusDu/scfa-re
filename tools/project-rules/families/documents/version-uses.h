// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// The Markdown uses of the build's version catalog.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#document-rules
#pragma once

#include "page-inputs.h"

#include <array>

namespace architecture_check
{
  struct DocumentVersions
  {
    using Facts = DocumentTree;
    static constexpr std::string_view id = "guide-tool-version";
    static constexpr std::string_view path = "docs/new.md";
    static constexpr std::array<DocumentSource, 1> catalog{{
      {"cmake/settings/tools.cmake",
       "scfa_library(SDL3 RELEASE 99.8.3 NEWEST github:libsdl-org/SDL)\n"
       "scfa_library(googletest RELEASE 99.8.4 NEWEST github:google/googletest)\n"
       "scfa_tool(LINUX llvm RELEASE 98.7.6)\n"
       "scfa_tool(LINUX image RELEASE ubuntu:97.6@sha256:digest)\n"
       "scfa_image(go RELEASE golang:96.5.4@sha256:digest)\n"},
    }};
    static constexpr std::array<PlantedBreach<DocumentSample>, 7> breaches{{
      {{{path,
         "Type `sdkmanager "
         // An example in the document fixture, with a synthetic Android API level.
         "\"platforms;android-99\"`.\n"},
        catalog},
       {path, 1, "installed by hand"}},
      {{{path, "The window comes from SDL 2.0.1.\n"}, catalog}, {path, 1, "sdl 2.0.1"}},
      {{{path, "It is [GoogleTest](https://a.org/x) release v9.9.\n"}, catalog}, {path, 1, "googletest 9.9"}},
      {{{path, "Type `llvm-98`.\n"}, catalog}, {path, 1, "a version in a text: llvm 98"}},
      {{{path, "Install LLVM 98.7.6.\n"}, catalog}, {path, 1, "a version in a text: llvm 98.7.6"}},
      {{{path, "In the `ubuntu:97.6` container.\n"}, catalog}, {path, 1, "a version in a text: ubuntu 97.6"}},
      {{{path, "Built with Go 96.5.4.\n"}, catalog}, {path, 1, "a version in a text: go 96.5.4"}},
    }};
    static constexpr std::array<DocumentSample, 4> clean{{
      {{path, "See https://github.com/libsdl-org/SDL/blob/release-2.0.1/x.c.\n"}, catalog},
      {{path, "[SDL](https://libsdl.org) takes 2.5 ms of 16.6.\n"}, catalog},
      {{"docs/changelog/x.md", "SDL is 99.8.3 now.\n"}, catalog},
      {{path, "Windows 11, clang-tidy, myllvm 98.7.6, LLVM 98.7.69 and LLVM's 2 parts.\n"}, catalog},
    }};
    static void Judge(const Facts& tree, Faults& faults);
  };

  struct DocumentRowWord
  {
    using Facts = DocumentTree;
    static constexpr std::string_view id = "guide-tool-row-word";
    static constexpr std::array<PlantedBreach<DocumentSample>, 1> breaches{{
      {{{kContributingDoc, "From `FLOOR` of [tools.cmake](cmake/settings/tools.cmake).\n"}, DocumentVersions::catalog},
       {kContributingDoc, 1, "names `FLOOR`, which no row"}},
    }};
    static constexpr std::array<DocumentSample, 1> clean{{
      {{kContributingDoc, "From `RELEASE` of [tools.cmake](cmake/settings/tools.cmake).\n"}, DocumentVersions::catalog},
    }};
    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
