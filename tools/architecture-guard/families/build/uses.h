// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The directions a build file or a file of the checker may use.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../../core/rule.h"
#include "layers.h"

#include <array>

namespace architecture_check
{
  void ReportEdge(
    const Rows& rows,
    const Command& command,
    std::string_view rule,
    std::string_view key,
    const std::string& file,
    const std::string& found,
    Faults& faults
  );
  struct LayerSample
  {
    std::string_view file;
    std::string_view text;
    std::string_view target;
    std::string_view targetText = {};
  };

  void CheckCheckerSources(const LayerFacts& tree, Faults& faults);

  struct LayerUpwards
  {
    using Facts = LayerFacts;
    static constexpr std::string_view id = "layer-upwards";
    static constexpr std::string_view scope = "build references and the checker's C++ includes";

    static constexpr std::string_view module = "cmake/base/planted.cmake";
    static constexpr std::string_view shell = "cmake/base/more.sh";
    static constexpr std::string_view core = "tools/architecture-guard/core/planted.h";
    static constexpr std::string_view facts = "tools/architecture-guard/facts/planted.h";
    static constexpr std::string_view reader = "tools/architecture-guard/readers/planted.h";
    static constexpr std::string_view policy = "tools/architecture-guard/families/build/planted.h";
    static constexpr std::string_view adapter = "tools/architecture-guard/adapters/planted.h";
    static constexpr std::string_view cli = "tools/architecture-guard/cli/planted.h";

#include "layer-upwards-samples.inc"

    static void Judge(const LayerFacts& tree, Faults& faults);
  };

  struct PathComputed
  {
    using Facts = LayerFacts;
    static constexpr std::string_view id = "path-computed";
    static constexpr std::string_view scope = "CMake includes and scripts";
    static constexpr std::array breaches{PlantedBreach<LayerSample>{
      {LayerUpwards::module, "include(\"${folder}/steps.cmake\")", {}},
      {LayerUpwards::module, 1, "no text shows"}
    }};
    static constexpr std::array clean{LayerSample{
      LayerUpwards::module,
      "include(\"${CMAKE_CURRENT_SOURCE_DIR}/cmake/base/more.cmake\")",
      "cmake/base/more.cmake"
    }};
    static void Judge(const Facts& tree, Faults& faults);
  };

  struct EdgeSample
  {
    std::string_view file;
    std::string_view text;
    std::string_view other;
    std::string_view definition;
    bool dispatchRow = false;
  };

  inline constexpr auto kLowerModule = "cmake/base/planted.cmake";
  inline constexpr auto kHigherModule = "cmake/launch/planted.cmake";
  inline constexpr auto kSettingsTable = "cmake/settings/planted.cmake";

  struct CallUpwards
  {
    using Facts = LayerGraph;
    static constexpr std::string_view id = "call-upwards";
    static constexpr std::string_view scope = "CMake function and macro calls";
    static constexpr std::array breaches{
      PlantedBreach<EdgeSample>{
        {kLowerModule,
         "function(shell)\nfunction(scfa_planted)\nendfunction()\nendfunction()\nscfa_planted()",
         kHigherModule,
         "function(scfa_planted)\nendfunction()"},
        {kLowerModule, 5, "it calls scfa_planted"}
      },
      PlantedBreach<EdgeSample>{
        {kLowerModule, "cmake_language(DEFER CALL SCFA_PLANTED)", kHigherModule, "function(scfa_planted)"},
        {kLowerModule, 1, "it calls scfa_planted"}
      },
      PlantedBreach<EdgeSample>{
        {kSettingsTable, "scfa_planted()", kHigherModule, "function(scfa_planted)"},
        {kSettingsTable, 1, "it calls scfa_planted"}
      },
      PlantedBreach<EdgeSample>{
        {kSettingsTable, "scfa_unknown_row()", {}, {}},
        {kSettingsTable, 1, "is not a settings row"}
      }
    };
    static constexpr std::array clean{
      EdgeSample{kHigherModule, "scfa_planted()", kLowerModule, "function(scfa_planted)"},
      EdgeSample{kSettingsTable, "scfa_rule()", kLowerModule, "function(scfa_rule)"},
      EdgeSample{kSettingsTable, "scfa_rule_change()", kLowerModule, "function(scfa_rule_change)"}
    };
    static void Judge(const Facts& tree, Faults& faults);
  };

  struct TargetUpwards
  {
    using Facts = LayerGraph;
    static constexpr std::string_view id = "target-upwards";
    static constexpr std::string_view scope = "CMake target operands";
    static constexpr std::array breaches{
      PlantedBreach<EdgeSample>{
        {kLowerModule, "if(TARGET higher)", kHigherModule, "add_library(higher INTERFACE)"},
        {kLowerModule, 1, "it uses target higher"}
      },
      PlantedBreach<EdgeSample>{
        {kLowerModule,
         "get_property(value TARGET higher PROPERTY EXCLUDE_FROM_ALL)",
         kHigherModule,
         "add_library(higher INTERFACE)"},
        {kLowerModule, 1, "it uses target higher"}
      },
      PlantedBreach<EdgeSample>{
        {kLowerModule,
         "set_property(TARGET higher PROPERTY EXCLUDE_FROM_ALL ON)",
         kHigherModule,
         "add_library(higher INTERFACE)"},
        {kLowerModule, 1, "it uses target higher"}
      },
      PlantedBreach<EdgeSample>{
        {kLowerModule,
         "get_target_property(value higher EXCLUDE_FROM_ALL)",
         kHigherModule,
         "add_library(higher INTERFACE)"},
        {kLowerModule, 1, "it uses target higher"}
      },
      PlantedBreach<EdgeSample>{
        {kLowerModule,
         "set(libraries higher)\ntarget_link_libraries(lower PRIVATE ${libraries})",
         kHigherModule,
         "add_library(higher INTERFACE)"},
        {kLowerModule, 2, "it uses target higher"}
      },
      PlantedBreach<EdgeSample>{
        {kLowerModule,
         "set(libraries m)\nlist(APPEND libraries higher)\nadd_dependencies(lower ${libraries})",
         kHigherModule,
         "add_library(higher INTERFACE)"},
        {kLowerModule, 3, "it uses target higher"}
      },
      PlantedBreach<EdgeSample>{
        {kLowerModule,
         "if(option)\nset(lib higher)\nelse()\nset(lib m)\nendif()\nadd_dependencies(lower ${lib})",
         kHigherModule,
         "add_library(higher INTERFACE)"},
        {kLowerModule, 6, "it uses target higher"}
      },
      PlantedBreach<EdgeSample>{
        {kLowerModule,
         "foreach(target IN ITEMS m higher)\nif(TARGET ${target})\nendif()\nendforeach()",
         kHigherModule,
         "add_library(higher INTERFACE)"},
        {kLowerModule, 2, "it uses target higher"}
      },
      PlantedBreach<EdgeSample>{
        {kLowerModule, "add_dependencies(lower higher_${kind})", kHigherModule, "add_custom_target(higher_${kind})"},
        {kLowerModule, 1, "it uses target higher_${kind}"}
      },
      PlantedBreach<EdgeSample>{
        {kLowerModule,
         "target_link_libraries(lower PRIVATE \"$<LINK_ONLY:higher>\")",
         kHigherModule,
         "add_library(higher INTERFACE)"},
        {kLowerModule, 1, "it uses target higher"}
      },
      PlantedBreach<EdgeSample>{
        {kLowerModule,
         "target_compile_definitions(lower PRIVATE \"LABEL=$<TARGET_PROPERTY:higher,LABEL>\")",
         kHigherModule,
         "add_library(higher INTERFACE)"},
        {kLowerModule, 1, "it uses target higher"}
      }
    };
    static constexpr std::array clean{
      EdgeSample{
        kLowerModule,
        "scfa_step(lower DOES \"describes higher\")",
        kHigherModule,
        "add_library(higher INTERFACE)"
      },
      EdgeSample{kLowerModule, "set(label ALIAS higher)", kHigherModule, "add_library(higher INTERFACE)"},
      EdgeSample{
        kLowerModule,
        "target_compile_definitions(lower PRIVATE LABEL=higher)",
        kHigherModule,
        "add_library(higher INTERFACE)"
      },
      EdgeSample{
        kHigherModule,
        "target_link_libraries(higher PRIVATE lower)",
        kLowerModule,
        "add_library(lower INTERFACE)"
      }
    };
    static void Judge(const Facts& tree, Faults& faults);
  };

  struct DispatchComputed
  {
    using Facts = LayerGraph;
    static constexpr std::string_view id = "dispatch-computed";
    static constexpr std::string_view scope = "opaque CMake dispatch";
    static constexpr std::array breaches{
      PlantedBreach<EdgeSample>{
        {kLowerModule, "cmake_language(CALL cmake_language EVAL CODE \"${code}\")", {}, {}, true},
        {kLowerModule, 1, "is computed"}
      },
      PlantedBreach<EdgeSample>{
        {kLowerModule, "cmake_language(EVAL CODE \"${code}\")", {}, {}, true},
        {kLowerModule, 1, "is computed"}
      },
      PlantedBreach<EdgeSample>{
        {kLowerModule, "cmake_language(CALL \"${command}\")", {}, {}},
        {kLowerModule, 1, "is computed"}
      },
      PlantedBreach<EdgeSample>{
        {kLowerModule, "cmake_language(EVAL CODE \"${code}\")", {}, {}},
        {kLowerModule, 1, "is computed"}
      },
      PlantedBreach<EdgeSample>{
        {kLowerModule, "cmake_language(DEFER \"${operation}\" message)", {}, {}},
        {kLowerModule, 1, "is computed"}
      }
    };
    static constexpr std::array clean{
      EdgeSample{kLowerModule, "cmake_language(DEFER CALL message(STATUS word))", {}, {}},
      EdgeSample{kLowerModule, "cmake_language(EVAL CODE [[message(STATUS word)]])", {}, {}}
    };
    static void Judge(const Facts& tree, Faults& faults);
  };
} // namespace architecture_check
