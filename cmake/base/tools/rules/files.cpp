// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// What kind a file is, how it is read, and where it belongs.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "inside.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iterator>
#include <list>
#include <sstream>
#include <stdexcept>

namespace rules
{
  // ---- What kind of file ----

  bool IsCMake(
    const std::string& name
  )
  {
    return name.ends_with(".cmake") || name.ends_with("CMakeLists.txt");
  }

  /** Whether the build is described or started by this file outside of cmake/. */
  bool IsBuildFileElsewhere(
    const std::string& name
  )
  {
    const std::string own = name.substr(name.rfind('/') + 1);
    return IsCMake(name) || name == kPresets || name == "scfa" || name == "scfa.cmd" || name == "build.ps1" ||
      name.starts_with("launch/") || name.starts_with(".github/workflows/") || name.starts_with(".github/actions/") ||
      own == "Dockerfile" || own.starts_with("Dockerfile.");
  }

  bool IsBuildFile(
    const std::string& name
  )
  {
    // A library's own files under dependencies/ are not ours; those of our side of it are in cmake/deps/.
    return !name.starts_with("dependencies/") && (name.starts_with("cmake/") || IsBuildFileElsewhere(name));
  }

  bool HasHead(
    const std::string& name
  )
  {
    return IsCMake(name) ||
      (name.starts_with("cmake/") && (name.ends_with(".cpp") || name.ends_with(".h") || name.ends_with(".sh")));
  }

  bool IsTest(
    const std::string& name
  )
  {
    return name.starts_with("tests/launch/") && name.ends_with(".cpp");
  }

  const Commands& CommandsIn(
    const Tree& tree,
    const std::string& name
  )
  {
    // Each text that a file had, as a planted fault gives it another one for a while.
    static std::map<std::string, std::list<std::pair<std::string, Commands>>> kept;
    const std::string& text = tree.texts.at(name);
    auto& versions = kept[name];
    for (const auto& [there, commands] : versions) {
      if (there == text) {
        return commands;
      }
    }
    versions.emplace_back(text, name.ends_with(".sh") ? ReadShell(name, text) : ReadCMake(name, text));
    return versions.back().second;
  }

  // ---- Rows ----

  Fields FieldsOf(
    const Command& command,
    const std::set<std::string>& keys
  )
  {
    Fields fields;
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

  bool SaysNothing(
    std::string text,
    std::string name
  )
  {
    for (std::string* const each : {&text, &name}) {
      std::string plain;
      for (const char c : *each) {
        const auto letter = static_cast<unsigned char>(c);
        if (std::isalnum(letter) != 0 || letter >= 0x80) {
          plain += static_cast<char>(std::tolower(letter));
        } else if (!plain.empty() && plain.back() != ' ') {
          plain += ' ';
        }
      }
      if (plain.ends_with(' ')) {
        plain.pop_back();
      }
      *each = plain;
    }
    // One word says no more than the name does: "test", "misc", "helper".
    return text == name || !text.contains(' ');
  }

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

  bool Names(
    const std::string& pattern,
    const std::string& name
  )
  {
    return pattern.ends_with('/') ? name.starts_with(pattern) : name == pattern;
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
      layer = entry == nullptr ? "" : entry->second.layer;
    } else {
      const std::size_t end = name.find('/', 6);
      layer = end == std::string::npos ? "" : name.substr(6, end - 6);
    }
    const auto place = std::ranges::find(rows.layers, layer);
    if (place != rows.layers.end()) {
      return place - rows.layers.begin();
    }
    for (const Exception& row : rows.exceptions) {
      if (withExceptions && row.rule == "file-owner" && std::ranges::any_of(row.files, [&](const std::string& file) {
        return Names(file, name);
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
    const Tree& tree,
    const std::string& file,
    std::string word
  )
  {
    static const std::vector<std::pair<std::string, bool>> starts{
      // whether it is the folder of the file, else the root
      {"${CMAKE_CURRENT_LIST_DIR}/", true},
      {"${CMAKE_CURRENT_FUNCTION_LIST_DIR}/", true},
      {"${CMAKE_CURRENT_SOURCE_DIR}/", true},
      {"${PROJECT_SOURCE_DIR}/", false},
      {"${SCFA_ROOT}/", false},
    };
    const std::string own = file.substr(0, file.rfind('/') + 1);
    std::vector<std::string> folders{own, ""};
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
    const Tree& tree,
    const std::string& file,
    const Command& command
  )
  {
    return command.name == "include" &&
      Resolve(tree, file, command.At(0)) == (BringsCMake(file) ? kAnyCMake : kLeast) &&
      command.At(1) == "NO_POLICY_SCOPE" && (BringsCMake(file) || command.At(2) == "NO_DIAGNOSTIC_SCOPE");
  }

  bool IsRead(
    const std::string& name
  )
  {
    return IsBuildFile(name) || IsTest(name) || name == kCodeOwners;
  }

  Tree ReadTree(
    const std::filesystem::path& root,
    std::istream& names
  )
  {
    Tree tree;
    for (std::string name; std::getline(names, name);) {
      std::erase(name, '\r');
      const std::filesystem::path file = root / std::filesystem::path(std::u8string(name.begin(), name.end()));
      const auto state = std::filesystem::symlink_status(file);
      if (name.empty() || !std::filesystem::exists(state)) {
        continue;
      }
      tree.names.insert(name);
      if (std::filesystem::is_symlink(state)) {
        tree.links.insert(name);
      } else if (IsRead(name)) {
        std::ifstream in(file, std::ios::binary);
        if (!in) {
          throw std::runtime_error(name + " cannot be read");
        }
        std::string text{std::istreambuf_iterator<char>(in), {}};
        std::erase(text, '\r');
        tree.texts[name] = std::move(text);
      }
    }
    return tree;
  }
} // namespace rules
