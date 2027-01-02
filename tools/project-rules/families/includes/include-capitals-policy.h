// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// A header of the system is included in small letters, as its file is named.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#letters-of-an-include
#pragma once

#include "../../core/evaluation.h"
#include "../../facts/capital-includes.h"

#include <map>
#include <set>
#include <span>
#include <string>
#include <vector>

namespace architecture_check
{
  /** The headers that stand in for those of Windows on the other systems. */
  inline constexpr std::string_view kStandInHeaders = "src/platform/posix/win32/";
  inline constexpr std::string_view kWindowsStandIn = "src/platform/posix/win32/windows.h"; ///< in the samples
  inline constexpr auto kCapitalHeaders = "cmake/settings/capital-headers.cmake";

  /** A header with a capital letter that no file of the repository is. */
  struct CapitalHeader
  {
    std::string header; ///< a trailing slash covers the folder that a library is included by
    std::string owner;  ///< who names it so
    int line = 0;
  };

  struct IncludeFacts
  {
    using Scope = TreeScope;

    const std::set<std::string>& names; ///< of all files, by their path from the root
    const std::map<std::string, CapitalIncludes>& files;
    std::span<const CapitalHeader> outside;
  };

  struct IncludeSample
  {
    std::string_view file;
    std::string_view text;
    std::string_view other = kWindowsStandIn;
    std::string_view rows = {};
  };

  struct IncludeCapitals
  {
    using Facts = IncludeFacts;
    static constexpr std::string_view id = "include-capitals";
    static constexpr std::string_view file = "src/moho/planted.cpp";
    static constexpr std::string_view standIn = "src/platform/posix/win32/Shlwapi.h";
    static constexpr std::string_view libraries =
      "scfa_capital_header(SDL3/ \"the library SDL\")\nscfa_capital_header(DirectXTex.h \"the library DirectXTex\")";

    static constexpr std::array breaches{
      PlantedBreach<IncludeSample>{{file, "#include <Windows.h>"}, {file, 1, "<Windows.h>"}},
      PlantedBreach<IncludeSample>{{file, "// one\n#include <WINDOWS.H>"}, {file, 2, "<WINDOWS.H>"}},
      PlantedBreach<IncludeSample>{{file, "/* a */ # include /* b */ <windowS.h>"}, {file, 1, "<windowS.h>"}},
      PlantedBreach<IncludeSample>{{file, "#include <ShellScalingApi.h>"}, {file, 1, "<ShellScalingApi.h>"}},
      PlantedBreach<IncludeSample>{{file, "#include <um/Windows.h>"}, {file, 1, "<um/Windows.h>"}},
      PlantedBreach<IncludeSample>{{file, "#include <GL/gl.h>"}, {file, 1, "<GL/gl.h>"}},
      PlantedBreach<IncludeSample>{{file, "#include \"Windows.h\""}, {file, 1, "win32/windows.h"}},
      PlantedBreach<IncludeSample>{{file, "#include \"um/Windows.h\""}, {file, 1, "\"um/Windows.h\""}},
      PlantedBreach<IncludeSample>{{file, "#include \"ShellScalingApi.h\""}, {file, 1, "no file of the repository"}},
      PlantedBreach<IncludeSample>{{file, "#include \"platform/posix/win32/Windows.h\""}, {file, 1, "win32/windows.h"}},
      PlantedBreach<IncludeSample>{{file, "#include_next <Windows.h>"}, {file, 1, "<Windows.h>"}},
      PlantedBreach<IncludeSample>{{file, "#if __has_include( <Windows.h>)"}, {file, 1, "<Windows.h>"}},
      PlantedBreach<IncludeSample>{{"src/planted.rc", "#include <Windows.h>"}, {"src/planted.rc", 1, "<Windows.h>"}},
      PlantedBreach<IncludeSample>{{"tests/planted.hpp", "#include <Psapi.h>"}, {"tests/planted.hpp", 1, "<Psapi.h>"}},
      PlantedBreach<IncludeSample>{{file, "", standIn}, {standIn, 1, "a stand-in"}},
      PlantedBreach<IncludeSample>{
        {file, "#include <windows.h>", {}, "scfa_capital_header(SDL3/ \"the library SDL\")"},
        {kCapitalHeaders, 1, "SDL3/"}
      },
      PlantedBreach<IncludeSample>{
        {file, "#include <Psapi.h>", {}, "scfa_capital_header(Psapi.h)"},
        {kCapitalHeaders, 1, "does not say"}
      },
      PlantedBreach<IncludeSample>{
        {file, "#include <Windows.h>", kWindowsStandIn, "scfa_capital_header(Windows.h \"the SDK of Windows\")"},
        {kCapitalHeaders, 1, "a header of Windows"}
      }
    };

    static constexpr std::array clean{
      IncludeSample{file, "#include <windows.h>\n#include \"platform/posix/win32/windows.h\"\n#include <um/windows.h>"},
      IncludeSample{file, "// #include <Windows.h>\nconst char* a = \"#include <Windows.h>\";"},
      IncludeSample{file, "#include <SDL3/SDL.h>\n#include \"DirectXTex.h\"", {}, libraries},
      IncludeSample{file, "#include \"moho/render/Camera.h\"\n#include \"../Camera.h\"", "src/moho/render/Camera.h"},
      IncludeSample{"dependencies/planted.cpp", "#include <Windows.h>"}
    };

    static void Judge(const Facts& tree, Faults& faults);
  };

  using IncludeRules = RuleList<TreeRule<IncludeCapitals>>;
} // namespace architecture_check
