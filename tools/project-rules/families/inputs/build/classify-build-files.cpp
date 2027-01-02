// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// How the build rules classify files, resolve paths and read row fields.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "../../build/build-input.h"
#include "../../selectors.h"
#include "../../../readers/read-build-text.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <sstream>

namespace architecture_check
{
  BuildInput::BuildInput(
    const Tree& tree,
    const CommandReader& read
  )
    : names(tree.names)
    , links(tree.links)
    , texts(tree.texts)
  {
    if (const auto presets = texts.find(kPresets); presets != texts.end()) {
      presetMinimum = ReadPresetMinimum(presets->second);
    }
    for (const auto& [file, text] : texts) {
      if (selection::commands(file)) {
        if (read) {
          commands.emplace(file, read(file, text));
        } else if (IsCMake(file)) {
          commands.emplace(file, ReadCMake(file, text));
        } else {
          commands.emplace(file, ReadShell(file, text));
        }
      }
    }
  }

  // ---- What kind of file ----

  bool IsCMake(
    const std::string& name
  )
  {
    return selection::cmake(name);
  }
  bool IsBuildFile(
    const std::string& name
  )
  {
    return selection::FileInput<BuildFileFacts>::paths(name);
  }
  bool HasHead(
    const std::string& name
  )
  {
    return selection::head(name);
  }
  bool IsCheck(
    const std::string& name
  )
  {
    return selection::FileInput<CppFile>::paths(name);
  }

  bool IsTest(
    const std::string& name
  )
  {
    return name.starts_with("tests/launch/") && name.ends_with(".cpp");
  }

  const Commands& CommandsIn(
    const BuildInput& tree,
    const std::string& name
  )
  {
    return tree.commands.at(name);
  }

  // ---- Rows ----

  RowFields FieldsOf(
    const Command& command,
    const std::set<std::string>& keys
  )
  {
    RowFields fields;
    std::string key;
    for (const Word& word : command.words) {
      if (keys.contains(word.text)) {
        key = word.text;
        fields[key];
      } else {
        fields[key].push_back(word.text);
      }
    }
    return fields;
  }

  std::string Joined(
    const std::vector<std::string>& words
  )
  {
    std::string text;
    for (const std::string& word : words) {
      text += (text.empty() ? "" : " ") + word;
    }
    return text;
  }

  // ---- Marks ----

  // ---- Layers ----

  const std::pair<const std::string, Entry>* EntryOf(
    const Rows& rows,
    const std::string& name
  )
  {
    const std::pair<const std::string, Entry>* best = nullptr;
    for (const auto& row : rows.entries) {
      const bool fits = row.first.ends_with('/') ? name.starts_with(row.first) : name == row.first;
      if (fits && (best == nullptr || row.first.size() > best->first.size())) {
        best = &row;
      }
    }
    return best;
  }

  long LayerOf(
    const Rows& rows,
    const std::string& name,
    const bool withExceptions
  )
  {
    std::string layer;
    if (!name.starts_with("cmake/")) {
      const auto* const entry = EntryOf(rows, name);
      if (entry != nullptr && entry->second.kind == "orchestrator" && name == "CMakeLists.txt") {
        return static_cast<long>(rows.layers.size());
      }
      layer = entry == nullptr ? "" : entry->second.layer;
    } else {
      const std::size_t end = name.find('/', 6);
      layer = end == std::string::npos ? "" : name.substr(6, end - 6);
    }
    const auto place = std::ranges::find(rows.layers, layer);
    if (place != rows.layers.end()) {
      return place - rows.layers.begin();
    }
    for (const BuildException& row : rows.exceptions) {
      if (withExceptions && row.rule == "file-owner" && std::ranges::any_of(row.files, [&](const std::string& file) {
        return !file.ends_with('/') && Names(file, name);
      })) {
        const auto known = std::ranges::find(rows.layers, row.layer);
        return known == rows.layers.end() ? -1 : known - rows.layers.begin();
      }
    }
    return -1;
  }

  std::string Normal(
    const std::string& path
  )
  {
    std::vector<std::string> parts;
    std::istringstream stream(path);
    for (std::string part; std::getline(stream, part, '/');) {
      if (part == ".." && !parts.empty() && parts.back() != "..") {
        parts.pop_back();
      } else if (part != "." && !part.empty()) {
        parts.push_back(part);
      }
    }
    std::string text;
    for (const std::string& part : parts) {
      text += (text.empty() ? "" : "/") + part;
    }
    return text;
  }

  std::string Resolve(
    const BuildInput& tree,
    const std::string& file,
    std::string word
  )
  {
    static const std::vector<std::pair<std::string, bool>> starts{
      // whether it is the folder of the file, else the root
      {"${CMAKE_CURRENT_LIST_DIR}/", true},
      {"${CMAKE_CURRENT_FUNCTION_LIST_DIR}/", true},
      {"${PROJECT_SOURCE_DIR}/", false},
      {"${SCFA_ROOT}/", false},
    };
    const std::string own = file.substr(0, file.rfind('/') + 1);
    std::vector<std::string> folders{own, ""};
    constexpr std::string_view sourceDir = "${CMAKE_CURRENT_SOURCE_DIR}/";
    if (word.starts_with(sourceDir)) {
      word.erase(0, sourceDir.size());
      if (!file.ends_with("CMakeLists.txt")) {
        // Preserve the local candidate and also look in the project that can include this module.
        folders = {own, ""};
      } else {
        folders = {own};
      }
    }
    for (const auto& [start, beside] : starts) {
      if (word.starts_with(start)) {
        word.erase(0, start.size());
        folders = {beside ? own : ""};
        break;
      }
    }
    if (word.find_first_of("$@<>") != std::string::npos) {
      return "";
    }
    for (const std::string& folder : folders) {
      for (const char* const end : {"", "/CMakeLists.txt"}) {
        if (const std::string path = Normal(folder + word + end); tree.names.contains(path)) {
          return path;
        }
      }
    }
    return "";
  }

  // ---- The least CMake ----

  bool SaysTheLeast(
    const BuildInput& tree,
    const std::string& file,
    const Command& command
  )
  {
    return command.name == "include" &&
      Resolve(tree, file, command.At(0)) == (BringsCMake(file) ? kAnyCMake : kLeast) &&
      command.At(1) == "NO_POLICY_SCOPE" && (BringsCMake(file) || command.At(2) == "NO_DIAGNOSTIC_SCOPE");
  }

} // namespace architecture_check
