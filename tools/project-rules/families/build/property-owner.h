// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Ownership of CMake global properties.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "uses.h"

namespace architecture_check
{
  struct GlobalOwner
  {
    using Facts = LayerGraph;
    static constexpr std::string_view id = "global-owner";
    static constexpr std::string_view scope = "CMake global property writers";
    static constexpr std::array breaches{
      PlantedBreach<EdgeSample>{
        {kLowerModule, "set_property(GLOBAL PROPERTY ${property} b)", {}, {}},
        {kLowerModule, 1, "global property operand has no literal name or prefix"}
      },
      PlantedBreach<EdgeSample>{
        {kLowerModule, "set(property PLANTED)\nget_property(value GLOBAL PROPERTY ${property})", {}, {}},
        {kLowerModule, 2, "global property operand has no literal name or prefix"}
      },
      PlantedBreach<EdgeSample>{
        {kLowerModule, "get_cmake_property(value ${property})", {}, {}},
        {kLowerModule, 1, "global property operand has no literal name or prefix"}
      },
      PlantedBreach<EdgeSample>{
        {kLowerModule,
         "get_property(value GLOBAL PROPERTY PLANTED_${arg})",
         kHigherModule,
         "set_property(GLOBAL PROPERTY PLANTED_${name} a)"},
        {kLowerModule, 1, "base takes launch"}
      },
      PlantedBreach<EdgeSample>{
        {kLowerModule,
         "set_property(GLOBAL PROPERTY PLANTED_read b)",
         kHigherModule,
         "set_property(GLOBAL PROPERTY PLANTED_${name} a)"},
        {kLowerModule, 1, "is also written by"}
      },
      PlantedBreach<EdgeSample>{
        {kHigherModule,
         "get_property(value GLOBAL PROPERTY PLANTED_${arg})",
         kLowerModule,
         "set_property(GLOBAL PROPERTY PLANTED_${name} a)"},
        {kHigherModule, 1, "in another layer"}
      },
      PlantedBreach<EdgeSample>{
        {kLowerModule,
         "get_property(value GLOBAL PROPERTY PLANTED)",
         kHigherModule,
         "set_property(GLOBAL PROPERTY PLANTED value)"},
        {kLowerModule, 1, "base takes launch"}
      },
      PlantedBreach<EdgeSample>{
        {kHigherModule,
         "set_property(GLOBAL PROPERTY PLANTED b)",
         kLowerModule,
         "set_property(GLOBAL PROPERTY PLANTED a)"},
        {kHigherModule, 1, "global property PLANTED is also written by"}
      }
    };
    static constexpr std::array clean{EdgeSample{
      kLowerModule,
      "set_property(GLOBAL PROPERTY PLANTED a)\nset_property(GLOBAL APPEND PROPERTY PLANTED b)",
      {},
      {}
    }};
    static void Judge(const Facts& tree, Faults& faults);
  };

} // namespace architecture_check
