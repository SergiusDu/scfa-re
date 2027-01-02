// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Refuses upward dependencies in the graph CMake actually generated.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
#pragma once

#include "../../core/evaluation.h"
#include "../../facts/target-reply.h"

namespace architecture_check
{
  struct GeneratedTargetUpwards
  {
    using Facts = TargetReply;
    static constexpr std::string_view id = "target-upwards";
    static constexpr std::string_view scope = "generated CMake target dependencies";

    struct Edge
    {
      int fromRank;
      int toRank;

      TargetReply Graph() const
      {
        return {
          {{"consumer", {fromRank, "consumer-owner"}}, {"producer", {toRank, "producer-owner"}}},
          {{"consumer", "producer"}}
        };
      }
    };

    static constexpr std::array breaches{
      PlantedBreach<Edge>{{1, 2}, {"consumer", 1, "consumer takes producer (producer-owner), of a layer above its own"}}
    };
    static constexpr std::array clean{Edge{2, 1}, Edge{2, 2}};

    static void Judge(
      const Facts& reply,
      Faults& faults
    )
    {
      for (const auto& [from, to] : reply.edges) {
        const auto lower = reply.layers.find(from);
        const auto higher = reply.layers.find(to);
        if (lower != reply.layers.end() && higher != reply.layers.end() && higher->second.rank > lower->second.rank) {
          faults.push_back(
            {std::string(id),
             from,
             1,
             to,
             from + " takes " + to + " (" + higher->second.number + "), of a layer above its own",
             "Move shared requirements down or move this use up"}
          );
        }
      }
    }
  };

  using TargetReplyRules = RuleList<TreeRule<GeneratedTargetUpwards>>;
} // namespace architecture_check
