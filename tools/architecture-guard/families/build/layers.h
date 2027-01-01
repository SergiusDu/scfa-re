// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Direct uses resolved against the inventory of the checkout.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "../../facts/cpp.h"
#include "../../facts/operands.h"
#include "../../core/rule.h"

#include <set>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace architecture_check
{
  inline constexpr std::string_view kArchitecture = "tools/architecture-guard/";

  enum class CMakeUseKind
  {
    Include,
    Script,
    Toolchain,
    Hook,
    PresetInclude
  };

  struct CMakeUse
  {
    std::string file;
    int line;
    std::string written;
    std::string target;
    long own;
    long other;
    CMakeUseKind kind;
  };

  struct CppUse
  {
    std::string_view file;
    int line;
    std::string target;
    bool include = false;
  };

  struct LayerFacts
  {
    using Scope = TreeScope;

    std::span<const std::string> layers;
    std::vector<CMakeUse> cmake;
    std::vector<CppUse> cpp;
    std::vector<std::string_view> sources;
    std::span<const CppFile> files{};
  };

  using Definitions = std::map<std::string, std::set<std::string>, std::less<>>;

  constexpr bool DeclaresTarget(
    const std::string_view command
  )
  {
    return command == "add_library" || command == "add_executable" || command == "add_custom_target" ||
      command == "scfa_target" || command == "scfa_step";
  }

  struct Rows;

  struct LayerGraph
  {
    using Scope = TreeScope;

    const Rows& rows;
    Commands commands;
    Commands opaque;
    std::vector<OperandBindings> operands;
    Definitions functions;
    Definitions targets;
    Definitions targetPrefixes;
    std::set<std::string> targetProjects;
  };

  inline std::string_view TargetProject(
    const LayerGraph& graph,
    const std::string_view file
  )
  {
    std::string_view project;
    for (const auto& root : graph.targetProjects) {
      if (root.size() > project.size() && file.starts_with(root)) {
        project = root;
      }
    }
    return project;
  }
} // namespace architecture_check
