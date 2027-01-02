// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Specific names shared by files and any later source of names.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#specific-names
#pragma once

#include "../../core/evaluation.h"

#include <set>

namespace architecture_check
{
  struct NamedThing
  {
    std::string_view kind;
    std::string_view name;
    std::string folded;
    std::vector<std::string_view> places;
    std::string_view subject;
  };

  struct NamingFacts
  {
    using Scope = TreeScope;
    std::span<const NamedThing> things;
    const std::set<std::string, std::less<>>& emptyWords;
  };

  struct SampleName
  {
    std::string_view kind;
    std::string_view name;
    std::string_view place;
  };

  struct NamingSample
  {
    std::span<const std::string_view> files{};
    std::span<const SampleName> additional{};
  };

  struct DuplicateNames
  {
    using Facts = NamingFacts;
    static constexpr std::string_view id = "name-duplicate";
    static constexpr std::array<std::string_view, 4>
      files{"fixture/one/Writer.cpp", "fixture/one/Writer.h", "fixture/two/writer.cmake", "outside/Writer.cpp"};
    static constexpr std::array secondKind{
      SampleName{"target", "Replay", "fixture/one/CMakeLists.txt"},
      SampleName{"target", "replay", "fixture/two/CMakeLists.txt"}
    };
    static constexpr std::array<std::string_view, 2> unicode{"fixture/one/Éditer.cpp", "fixture/two/éditer.cpp"};
    static constexpr std::array<std::string_view, 2> otherPairFiles{
      "fixture/workflows/probe.yml",
      "fixture/checks/probe.cmake"
    };
    static constexpr std::array thirdOfPair{
      SampleName{"file", "probe", ".github/workflows/probe.yml"},
      SampleName{"file", "probe", "cmake/launch/checks/probe.cmake"},
      SampleName{"file", "probe", "elsewhere/probe.txt"}
    };
    static constexpr std::array<ExpectedFault, 2> moreOfTriple{
      ExpectedFault{".github/workflows/probe.yml", 1, ".github/workflows/probe.yml, cmake/launch/checks/probe.cmake, elsewhere/probe.txt"},
      ExpectedFault{"cmake/launch/checks/probe.cmake", 1, ".github/workflows/probe.yml, cmake/launch/checks/probe.cmake, elsewhere/probe.txt"}
    };
    static constexpr std::array breaches{
      PlantedBreach<NamingSample>{{unicode}, {"fixture/one/Éditer.cpp", 1, "fixture/two/éditer.cpp"}},
      PlantedBreach<NamingSample>{
        {files},
        {"fixture/one/Writer.cpp", 1, "fixture/one/Writer.h, fixture/two/writer.cmake"}
      },
      PlantedBreach<NamingSample>{{{}, secondKind}, {"fixture/one/CMakeLists.txt", 1, "target name"}},
      PlantedBreach<NamingSample>{
        {otherPairFiles},
        {"fixture/checks/probe.cmake", 1, "fixture/checks/probe.cmake, fixture/workflows/probe.yml"}
      },
      PlantedBreach<NamingSample>{
        {{}, thirdOfPair},
        {".github/workflows/probe.yml", 1, ".github/workflows/probe.yml, cmake/launch/checks/probe.cmake, elsewhere/probe.txt"},
        moreOfTriple
      }
    };
    static constexpr std::array pairOfNames{
      SampleName{"file", "probe", ".github/workflows/probe.yml"},
      SampleName{"file", "probe", "cmake/launch/checks/probe.cmake"}
    };
    static constexpr std::array<std::string_view, 4> cleanFiles{
      "fixture/one/Writer.cpp",
      "fixture/one/Writer.h",
      "fixture/one/CMakeLists.txt",
      "fixture/two/CMakeLists.txt"
    };
    static constexpr std::array clean{
      NamingSample{cleanFiles},
      NamingSample{{}, pairOfNames}
    };
    static void Judge(const Facts& facts, Faults& faults);
  };

  struct NeighbourNamePrefixes
  {
    using Facts = NamingFacts;
    static constexpr std::string_view id = "name-neighbour-prefix";
    static constexpr std::array<std::string_view, 3> files{
      "fixture/one/Write.cmake",
      "fixture/one/write-file.cmake",
      "fixture/two/writer.cmake"
    };
    static constexpr std::array breaches{
      PlantedBreach<NamingSample>{{files}, {"fixture/one/Write.cmake", 1, "fixture/one/write-file.cmake"}}
    };
    static constexpr std::array<std::string_view, 2> cleanFiles{
      "fixture/one/write.cmake",
      "fixture/two/write-file.cmake"
    };
    static constexpr std::array clean{NamingSample{cleanFiles}};
    static void Judge(const Facts& facts, Faults& faults);
  };

  struct EmptyNames
  {
    using Facts = NamingFacts;
    static constexpr std::string_view id = "name-empty-word";
    static constexpr std::array<std::string_view, 1> file{"fixture/one/MISC.cmake"};
    static constexpr std::array<std::string_view, 1> folder{"fixture/Common/specific.cmake"};
    static constexpr std::array breaches{
      PlantedBreach<NamingSample>{{file}, {"fixture/one/MISC.cmake", 1, "empty word"}},
      PlantedBreach<NamingSample>{{folder}, {"fixture/Common", 1, "empty word"}}
    };
    static constexpr std::array<std::string_view, 1> cleanFiles{"fixture/common-operations/new-command.cmake"};
    static constexpr std::array clean{NamingSample{cleanFiles}};
    static void Judge(const Facts& facts, Faults& faults);
  };

  using SpecificNameRules = RuleList<TreeRule<DuplicateNames>, TreeRule<NeighbourNamePrefixes>, TreeRule<EmptyNames>>;
} // namespace architecture_check
