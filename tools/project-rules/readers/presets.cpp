// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads the minimum CMake version and paths declared in a preset file.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "read-build-text.h"

#include "yaml-tree.h"

#include <algorithm>

namespace architecture_check
{
  namespace
  {
    yaml::Node Member(
      yaml::Node node,
      ryml::csubstr name
    )
    {
      return node.readable() && node.is_map() ? node.find_child(name) : yaml::Node{};
    }

    bool IsString(
      yaml::Node node
    )
    {
      return node.readable() && node.has_val() && node.is_val_quoted();
    }
  } // namespace

  std::optional<std::string> ReadPresetMinimum(
    std::string_view text
  )
  {
    try {
      const yaml::Document document("presets", text, yaml::Syntax::Json, false);
      const auto minimum = Member(document.Root(), "cmakeMinimumRequired");
      if (!minimum.readable() || !minimum.is_map() || minimum.num_children() != 3) {
        return std::nullopt;
      }
      std::string version;
      for (const ryml::csubstr name : {ryml::csubstr("major"), ryml::csubstr("minor"), ryml::csubstr("patch")}) {
        const auto field = Member(minimum, name);
        if (!field.readable() || !field.has_val() || field.is_val_quoted()) {
          return std::nullopt;
        }
        const auto value = yaml::View(field.val());
        if (value.empty() || !std::ranges::all_of(value, AsciiDigit)) {
          return std::nullopt;
        }
        if (!version.empty()) {
          version += '.';
        }
        version += value;
      }
      return version;
    } catch (const yaml::Error&) {
      return std::nullopt;
    }
  }

  std::vector<PresetPath> ReadPresetPaths(
    const std::string& text
  )
  {
    std::vector<PresetPath> paths;
    try {
      const yaml::Document document("presets", text, yaml::Syntax::Json);
      const auto add = [&](yaml::Node node, PresetPathKind kind) {
        if (IsString(node)) {
          paths.push_back({kind, std::string(yaml::View(node.val())), document.ScalarLine(document.Value(node))});
        }
      };
      if (const auto includes = Member(document.Root(), "include"); includes.readable() && includes.is_seq()) {
        for (const auto item : includes.children()) {
          add(item, PresetPathKind::Include);
        }
      }
      if (const auto presets = Member(document.Root(), "configurePresets"); presets.readable() && presets.is_seq()) {
        for (const auto item : presets.children()) {
          add(Member(item, "toolchainFile"), PresetPathKind::Toolchain);
        }
      }
    } catch (const yaml::Error&) {
      // The minimum-version rule and CMake diagnose unreadable presets.
    }
    return paths;
  }

  std::vector<std::string> ReadPresetNames(
    const std::string& text
  )
  {
    std::vector<std::string> names;
    try {
      const yaml::Document document("presets", text, yaml::Syntax::Json);
      for (const ryml::csubstr kind :
           {ryml::csubstr("configurePresets"), ryml::csubstr("buildPresets"), ryml::csubstr("testPresets")}) {
        const auto presets = Member(document.Root(), kind);
        if (!presets.readable() || !presets.is_seq()) {
          continue;
        }
        for (const auto item : presets.children()) {
          if (const auto name = Member(item, "name"); IsString(name)) {
            names.emplace_back(yaml::View(name.val()));
          }
        }
      }
    } catch (const yaml::Error&) {
      // The minimum-version rule and CMake diagnose unreadable presets.
    }
    return names;
  }
} // namespace architecture_check
