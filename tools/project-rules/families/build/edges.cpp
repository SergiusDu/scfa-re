// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// A layer uses itself and those below it, by paths that are written out.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "uses.h"

#include "build-input.h"

#include <algorithm>
#include <cctype>

namespace architecture_check
{
  namespace
  {
    bool RowCall(
      const std::string_view name
    )
    {
      static constexpr std::array rows{
        "scfa_answer_for_build",
        "scfa_cache_kind",
        "scfa_capital_header",
        "scfa_cells",
        "scfa_default",
        "scfa_dimension",
        "scfa_dispatch",
        "scfa_entry",
        "scfa_empty_names",
        "scfa_exception",
        "scfa_flags",
        "scfa_how",
        "scfa_image",
        "scfa_layer",
        "scfa_library",
        "scfa_manual",
        "scfa_marks",
        "scfa_mode",
        "scfa_mode_was",
        "scfa_name_scope",
        "scfa_native_input_owner",
        "scfa_never",
        "scfa_no_use_for",
        "scfa_only",
        "scfa_only_by_a_row",
        "scfa_owner",
        "scfa_part",
        "scfa_played",
        "scfa_processor",
        "scfa_prescribed_filename",
        "scfa_released",
        "scfa_rule",
        "scfa_rule_change",
        "scfa_setting",
        "scfa_sources",
        "scfa_stored_profile",
        "scfa_support",
        "scfa_switch",
        "scfa_system",
        "scfa_takes_no_pull_requests",
        "scfa_telemetry_analysis_header",
        "scfa_telemetry_port",
        "scfa_tests_of",
        "scfa_tool",
        "scfa_uncached",
        "scfa_usual",
        "scfa_was",
        "scfa_workflow_writes",
        "scfa_written_by_others"
      };
      return std::ranges::find(rows, name) != rows.end();
    }

  } // namespace

  void ReportEdge(
    const Rows& rows,
    const Command& command,
    const std::string_view rule,
    const std::string_view key,
    const std::string& file,
    const std::string& found,
    Faults& faults
  )
  {
    const long own = LayerOf(rows, command.file);
    const long other = LayerOf(rows, file);
    if (own < 0 || other <= own) {
      return;
    }
    const std::string_view higher = other == static_cast<long>(rows.layers.size())
      ? std::string_view("orchestrator")
      : std::string_view(rows.layers[static_cast<std::size_t>(other)]);
    faults.push_back(
      {std::string(rule),
       command.file,
       command.line,
       std::string(key),
       found + ", of a layer above its own (" + rows.layers[static_cast<std::size_t>(own)] + " takes " +
         std::string(higher) + ")",
       "Move the part that both need down, or this use up. See docs/rules/architecture-comes-before-code.md"}
    );
  }

  void CallUpwards::Judge(
    const LayerGraph& tree,
    Faults& faults
  )
  {
    for (const auto& command : tree.commands) {
      if (command.file.starts_with("cmake/settings/") && command.name.starts_with("scfa_")) {
        if (!RowCall(command.name)) {
          faults.push_back(
            {std::string(id),
             command.file,
             command.line,
             command.name,
             "it calls " + command.name + ", which is not a settings row",
             "Move the call to the owning layer and leave its row in settings"}
          );
        }
        continue;
      }
      const auto definition = tree.functions.find(command.name);
      if (definition == tree.functions.end()) {
        continue;
      }
      for (const auto& owner : definition->second) {
        ReportEdge(
          tree.rows, command, id, command.name, owner, "it calls " + command.name + " defined in " + owner, faults
        );
      }
    }
  }

  void DispatchComputed::Judge(
    const LayerGraph& tree,
    Faults& faults
  )
  {
    for (const auto& command : tree.opaque) {
      faults.push_back(
        {std::string(id),
         command.file,
         command.line,
         "dispatch",
         "the command of " + Line(command) + " is computed",
         "Write the command out, or name its possible calls in a scfa_dispatch row"}
      );
    }
  }
} // namespace architecture_check
