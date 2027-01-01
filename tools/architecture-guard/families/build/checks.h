// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// What the rule and its samples ask of the C++ reader.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../../core/rule.h"
#include "../../facts/cpp.h"

#include <array>

namespace architecture_check
{
  struct CppSample
  {
    std::string_view file;
    std::string_view text;
  };

  struct CheckRegex
  {
    using Facts = CppFile;
    static constexpr std::string_view id = "check-regex";
    static constexpr std::string_view scope = "C++ of the build's checks";
    static constexpr std::string_view file = "tools/architecture-guard/families/build/planted.cpp";

    static constexpr std::array breaches{
      PlantedBreach<CppSample>{
        {"tests/launch/DisplayRules.cpp", "#include <regex>"},
        {"tests/launch/DisplayRules.cpp", 1, "regex in a check"}
      },
      PlantedBreach<CppSample>{{file, "#include <regex>"}, {file, 1, "regex in a check"}},
      PlantedBreach<CppSample>{{file, "#include \"regex\""}, {file, 1, "regex in a check"}},
      PlantedBreach<CppSample>{
        {file, "/* quoted header */ # include /* here */ \"regex\""},
        {file, 1, "regex in a check"}
      },
      PlantedBreach<CppSample>{{file, "std::regex a; std::regex b;"}, {file, 1, "regex in a check"}},
      PlantedBreach<CppSample>{
        {file, "const bool found = std::regex_search(text, pattern);"},
        {file, 1, "regex_search in a check"}
      },
      PlantedBreach<CppSample>{
        {file, "for (std::sregex_iterator at(a, b, c), end; at != end; ++at) {}"},
        {file, 1, "sregex_iterator in a check"}
      },
      PlantedBreach<CppSample>{{file, "auto m = ctre::match<\"a+\">(text);"}, {file, 1, "ctre in a check"}},
      PlantedBreach<CppSample>{{file, "RE2 pattern(\"a+\");"}, {file, 1, "RE2 in a check"}},
      PlantedBreach<CppSample>{
        {file, "pcre2_match(code, text, size, 0, 0, data, nullptr);"},
        {file, 1, "pcre2_match in a check"}
      },
      PlantedBreach<CppSample>{{file, "regcomp(&pattern, \"a+\", 0);"}, {file, 1, "regcomp in a check"}},
      PlantedBreach<CppSample>{{file, "/* a comment */ std::regex a; // and more"}, {file, 1, "regex in a check"}},
      PlantedBreach<CppSample>{{file, R"cpp(const char* a = "\""; std::regex b;)cpp"}, {file, 1, "regex in a check"}},
      PlantedBreach<CppSample>{
        {file, R"cpp(const char* a = R"x(")x"; std::regex b;)cpp"},
        {file, 1, "regex in a check"}
      },
      PlantedBreach<CppSample>{
        {file, R"cpp(const char a = '"'; const int b = 1'000; std::regex c;)cpp"},
        {file, 1, "regex in a check"}
      },
    };

    static constexpr std::array clean{
      CppSample{file, R"cpp(
// no std::regex here
/* nor std::regex here */
const char* c = "std::regex";
const char* d = R"x("std::regex")x";
int nonregex_count = 0;
)cpp"},
      CppSample{"src/moho/misc/planted.cpp", "#include <regex>"},
    };

    static void Judge(const CppFile& file, Faults& faults);
  };

} // namespace architecture_check
