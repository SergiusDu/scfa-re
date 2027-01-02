// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// A layer uses itself and those below it, by paths that are written out.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "uses.h"

#include <algorithm>

namespace architecture_check
{
  namespace
  {
    constexpr std::array layers{"core", "facts", "application", "readers", "policies", "assembly", "adapters", "cli"};

    std::string_view ArchitectureLayer(
      const std::string_view file
    )
    {
      const auto rest = file.substr(kArchitecture.size());
      if (rest.starts_with("families/")) {
        const bool input =
          rest.starts_with("families/inputs/") || rest == "families/selectors.cpp" || rest == "families/selectors.h";
        return input ? "assembly" : "policies";
      }
      return rest.substr(0, rest.find('/'));
    }

    bool Allowed(
      const std::string_view from,
      const std::string_view to
    )
    {
      if (from == to || to == "core") {
        return true;
      }
      if (from == "adapters") {
        return to != "cli";
      }
      if (from == "cli") {
        return to == "adapters";
      }
      if (from == "assembly") {
        return to == "application" || to == "readers" || to == "facts" || to == "policies";
      }
      return (from == "readers" || from == "policies" || from == "application") && to == "facts";
    }

    void Upwards(
      const std::string_view file,
      const int line,
      const std::string& target,
      const std::string_view own,
      const std::string_view other,
      Faults& faults
    )
    {
      faults.push_back(
        {std::string(LayerUpwards::id),
         std::string(file),
         line,
         target,
         "it takes " + target + ", of a layer above its own (" + std::string(own) + " takes " + std::string(other) +
           ")",
         "Move the part that both need down, or this call up. See docs/rules/architecture-comes-before-code.md"}
      );
    }
  } // namespace

  void LayerUpwards::Judge(
    const LayerFacts& tree,
    Faults& faults
  )
  {
    for (const CMakeUse& use : tree.cmake) {
      if (
        use.kind == CMakeUseKind::Toolchain && !use.target.empty() && !use.target.starts_with("cmake/base/toolchains/")
      ) {
        faults.push_back(
          {std::string(id),
           use.file,
           use.line,
           use.target,
           "preset toolchain " + use.target + " lies outside cmake/base/toolchains/",
           "Name the toolchain owned by the base layer"}
        );
      } else if (
        (use.kind == CMakeUseKind::PresetInclude || use.kind == CMakeUseKind::Hook) && !use.target.empty() &&
        use.other < 0
      ) {
        faults.push_back(
          {std::string(id),
           use.file,
           use.line,
           use.target,
           "it loads " + use.target + " with no layer",
           "Declare its owning layer"}
        );
      } else if (use.own >= 0 && use.other > use.own) {
        Upwards(
          use.file,
          use.line,
          use.target,
          tree.layers[static_cast<std::size_t>(use.own)],
          use.other == static_cast<long>(tree.layers.size())
            ? std::string_view("orchestrator")
            : std::string_view(tree.layers[static_cast<std::size_t>(use.other)]),
          faults
        );
      }
    }

    for (const auto file : tree.sources) {
      if (std::ranges::find(layers, ArchitectureLayer(file)) == layers.end()) {
        faults.push_back(
          {std::string(id),
           std::string(file),
           1,
           "layer",
           "it lies in no architecture layer",
           "Put it into the folder of the layer that answers for it"}
        );
      }
    }
    for (const CppUse& use : tree.cpp) {
      const auto own = ArchitectureLayer(use.file);
      if (use.target.empty()) {
        faults.push_back(
          {std::string(id),
           std::string(use.file),
           use.line,
           "include",
           "no text shows which file its include names",
           "Write the header path out"}
        );
        continue;
      }
      if (use.file.ends_with("/adapters/hash.cpp") && use.target == "src/scfa/core/algorithms/SHA256.h") {
        continue;
      }
      if (!use.target.starts_with(kArchitecture)) {
        Upwards(use.file, use.line, use.target, own, "outside the checker", faults);
        continue;
      }
      const auto other = ArchitectureLayer(use.target);
      if (!Allowed(own, other)) {
        Upwards(use.file, use.line, use.target, own, other, faults);
      }
    }
    CheckCheckerSources(tree, faults);
  }

  void PathComputed::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    for (const CMakeUse& use : tree.cmake) {
      if (use.target.empty()) {
        faults.push_back(
          {std::string(id),
           std::string(use.file),
           use.line,
           "path",
           "no text shows which file " + std::string(use.written) + " is",
           "Write the path out: ${CMAKE_CURRENT_LIST_DIR}/, then the folder of the layer and the name of the file",
           {},
           std::string(use.written)}
        );
      }
    }
  }
} // namespace architecture_check
