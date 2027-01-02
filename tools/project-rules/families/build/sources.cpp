// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Where a source of the project may lie. It asks the names alone, so a source costs no reading.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "text-rules.h"

#include <algorithm>

namespace architecture_check
{
  namespace
  {
    /** Whether git has a file of ours here that some compiler takes. What belongs to a library, or to the build, has
     * rules of its own. */
    bool IsSource(
      const std::string& name
    )
    {
      static const std::set<std::string> kinds{"S",  "asm",  "c",  "cc",   "comp", "cpp", "cxx", "frag",
                                               "fx", "glsl", "h",  "hlsl", "hpp",  "inc", "inl", "java",
                                               "kt", "m",    "mm", "rc",   "rs",   "vert"};
      const std::size_t dot = name.rfind('.');
      return dot != std::string::npos && name.find('/', dot) == std::string::npos &&
        kinds.contains(name.substr(dot + 1)) && !name.starts_with("dependencies/") && !name.starts_with("cmake/");
    }

    /** Whether `name` lies in `folder`, whose last part can be `*`, for each folder there: tests/<any>/. */
    bool LiesIn(
      const std::string& folder,
      const std::string& name
    )
    {
      if (!folder.ends_with("/*/")) {
        return name.starts_with(folder);
      }
      const std::string above = folder.substr(0, folder.size() - 2);
      return name.starts_with(above) && name.find('/', above.size()) != std::string::npos;
    }
  } // namespace

  void SourcePlace::Judge(
    const Facts& input,
    Faults& faults
  )
  {
    const auto& tree = input.tree;
    const auto& rows = input.rows;
    std::set<std::string> read;
    for (const std::string& name : tree.names) {
      if (!IsSource(name)) {
        continue;
      }
      bool lies = false;
      for (const auto& [folder, line] : rows.sources) {
        if (LiesIn(folder, name)) {
          lies = true;
          read.insert(folder);
        }
      }
      if (!lies) {
        faults.push_back(
          {"source-place",
           name,
           1,
           "place",
           "it lies in no folder for sources",
           std::string("Put it into the folder of what it belongs to; a new one needs a row scfa_sources in ") +
             kOwners}
        );
      }
    }
    for (const auto& [folder, line] : rows.sources) {
      if (!read.contains(folder)) {
        faults.push_back(
          {"source-place", kOwners, line, "row", folder + " has no source any more", "Take out its row"}
        );
      }
    }
  }
} // namespace architecture_check
