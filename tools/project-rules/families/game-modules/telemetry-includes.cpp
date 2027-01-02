// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Refuses the headers by which the engine, the game's telemetry and its analysis would reach into each other.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#modules-of-the-game
#include "telemetry-includes.h"

#include <set>
#include <utility>

namespace architecture_check
{
  namespace
  {
    using FileAndHeader = std::pair<std::string_view, std::string_view>;

    std::set<FileAndHeader> PermittedIncludes(
      const std::span<const GameModulePermit> rows
    )
    {
      std::set<FileAndHeader> permitted;
      for (const auto& row : rows) {
        permitted.emplace(row.file, row.word);
      }
      return permitted;
    }
  } // namespace

  void TelemetryIncludes::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    const auto ports = PermittedIncludes(tree.telemetryPorts);
    const auto shared = PermittedIncludes(tree.analysisHeaders);
    std::set<std::pair<std::string, std::string>> needed;
    const auto allowed = [&](const std::string& path, const std::string& header) {
      if (path.starts_with(kTelemetry)) {
        return !header.starts_with("src/moho/ui/") && !header.starts_with("src/moho/render/Performance") &&
          !header.starts_with(kTelemetryAnalysis);
      }
      if (path.starts_with(kTelemetryAnalysis)) {
        if (!header.starts_with(kEngineSources) || !tree.names.contains(header)) {
          return true;
        }
        needed.emplace("", header);
        return shared.contains({"", header});
      }
      if (!header.starts_with(kTelemetry)) {
        return true;
      }
      needed.emplace(path, header);
      return ports.contains({path, header});
    };
    for (const auto& [path, uses] : tree.files) {
      for (const auto& use : uses.rows) {
        if (use.kind == GameModuleUseKind::NativeInputName || path.starts_with(kSharedInput)) {
          continue; // the shared input has a rule of its own, and it is stricter
        }
        const auto spelled = uses.WordOf(use);
        if (!allowed(path, IncludedFile(tree, path, spelled))) {
          faults.push_back(
            {std::string(id),
             path,
             static_cast<int>(use.line),
             std::string(spelled),
             "it reaches over a border of the game's telemetry by " + std::string(spelled),
             "Hand the value over at the port of the telemetry: docs/development/build/CHECKS.md#modules-of-the-game"}
          );
        }
      }
    }
    const auto refuseNeedless = [&](const std::span<const GameModulePermit> rows, const std::string_view folder) {
      for (const auto& row : rows) {
        if (HasFileBelow(tree.names, folder) && !needed.contains({row.file, row.word})) {
          faults.push_back(
            {std::string(id),
             kTelemetryPorts,
             row.line,
             row.word,
             (row.file.empty() ? "the analysis" : row.file) + " may include " + row.word +
               ", and nothing there includes it",
             "Take the header out of the row"}
          );
        }
      }
    };
    refuseNeedless(tree.telemetryPorts, kTelemetry);
    refuseNeedless(tree.analysisHeaders, kTelemetryAnalysis);
  }
} // namespace architecture_check
