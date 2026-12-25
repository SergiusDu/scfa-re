// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// A layer uses itself and those below it, by paths that are written out.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "inside.h"

namespace rules
{
  namespace
  {
    struct Use
    {
      std::string target;  ///< the file, or "" when no text shows it
      std::string written; ///< as it stands there
      int line = 0;
    };

    /** What a file includes, starts with -P or adds as a folder. */
    std::vector<Use> UsesOf(
      const Tree& tree,
      const std::string& file
    )
    {
      static const std::regex module("[A-Z][A-Za-z0-9]*"); // include(CheckCXXSourceCompiles), one of CMake's own
      std::vector<Use> uses;
      for (const Command& command : CommandsIn(tree, file)) {
        for (std::size_t at = 0; at < command.words.size(); ++at) {
          const std::string& word = command.words[at].text;
          const bool taken = at == 0 && (command.name == "include" || command.name == "add_subdirectory");
          if (!taken && !(at > 0 && command.At(at - 1) == "-P")) {
            continue;
          }
          if (
            command.name == "include" && std::regex_match(word, module) &&
            !tree.names.contains("cmake/" + word + ".cmake")
          ) {
            continue;
          }
          const int line = command.name == "sh" ? LineAt(tree.texts.at(file), command.words[at].begin) : command.line;
          uses.push_back({Resolve(tree, file, word), word, line});
        }
      }
      return uses;
    }
  } // namespace

  void Uses(
    const Tree& tree,
    const Rows& rows,
    Faults& faults
  )
  {
    for (const auto& [name, text] : tree.texts) {
      if (!IsBuildFile(name) || !(IsCMake(name) || name.ends_with(".sh"))) {
        continue;
      }
      const long own = LayerOf(rows, name);
      for (const Use& use : UsesOf(tree, name)) {
        if (use.target.empty()) {
          faults.push_back(
            {"path-computed",
             name,
             use.line,
             "path",
             "no text shows which file " + use.written + " is",
             "Write the path out: ${CMAKE_CURRENT_LIST_DIR}/, then the folder of the layer and the name of the file"}
          );
          continue;
        }
        const long other = LayerOf(rows, use.target);
        if (own >= 0 && other > own) {
          faults.push_back(
            {"layer-upwards",
             name,
             use.line,
             use.target,
             "it takes " + use.target + ", of a layer above its own (" + rows.layers[static_cast<std::size_t>(own)] +
               " takes " + rows.layers[static_cast<std::size_t>(other)] + ")",
             "Move the part that both need down, or this call up"}
          );
        }
      }
    }
  }
} // namespace rules
