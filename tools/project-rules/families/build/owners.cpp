// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Each file has a layer, and each row of a file or a person is true.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "text-rules.h"

#include <algorithm>
#include <sstream>

namespace architecture_check
{
  void FileOwner::Judge(
    const Facts& input,
    Faults& faults
  )
  {
    const auto& tree = input.tree;
    const auto& rows = input.rows;
    std::set<std::string> read;
    for (const std::string& name : tree.names) {
      if (!IsBuildFile(name)) {
        continue;
      }
      if (tree.links.contains(name)) {
        faults.push_back(
          {"file-owner",
           name,
           1,
           "link",
           "it is a link, and git on Windows writes a text file for one",
           "Name the file itself"}
        );
      }
      if (const auto* const entry = name.starts_with("cmake/") ? nullptr : EntryOf(rows, name); entry != nullptr) {
        read.insert(entry->first);
        if (name == "CMakeLists.txt" && entry->second.kind != "orchestrator") {
          faults.push_back(
            {"file-owner",
             kOwners,
             entry->second.line,
             "role",
             "the root project has no orchestrator role",
             "Give the root KIND orchestrator"}
          );
        }
      }
      if (LayerOf(rows, name, false) < 0) {
        faults.push_back(
          {"file-owner",
           name,
           1,
           "layer",
           "it lies in no layer",
           name.starts_with("cmake/") ? "Put it into the folder of the layer that answers for it"
                                      : std::string("Give it a row scfa_entry in ") + kOwners}
        );
      }
    }
    for (const auto& [path, entry] : rows.entries) {
      if (!read.contains(path)) {
        faults.push_back(
          {"file-owner", kOwners, entry.line, "row", path + " names no file any more", "Take out its row"}
        );
      }
      if (
        (entry.kind != "orchestrator" || path != "CMakeLists.txt" || !entry.layer.empty()) &&
        std::ranges::find(rows.layers, entry.layer) == rows.layers.end()
      ) {
        faults.push_back(
          {"file-owner",
           kOwners,
           entry.line,
           "row",
           path + " has the layer `" + entry.layer + "`, which is not there",
           "Name one of the rows scfa_layer"}
        );
      }
    }
    if (const auto text = tree.texts.find(kCodeOwners); text != tree.texts.end()) {
      std::istringstream lines(text->second);
      std::vector<std::string> there;
      for (std::string line; std::getline(lines, line);) {
        if (!line.empty() && line.front() != '#') {
          there.push_back(line);
        }
      }
      if (there != rows.owners) {
        faults.push_back(
          {"file-owner",
           kCodeOwners,
           1,
           "people",
           "it names other people than the rows scfa_owner",
           std::string("Change ") + kOwners + ", and write its rows here in their order"}
        );
      }
    } else {
      faults.push_back(
        {"file-owner",
         kCodeOwners,
         1,
         "people",
         "CODEOWNERS is missing or unreadable",
         "Write its owners from cmake/settings/owners.cmake"}
      );
    }
  }
} // namespace architecture_check
