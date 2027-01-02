// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// What the files of the rules share with each other, and nobody else needs.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#pragma once

#include "../../facts/check-inventory.h"
#include "../../facts/cpp.h"
#include "layers.h"
#include "../../core/excused-findings.h"

#include <utility>

namespace architecture_check
{
  struct BuildInput
  {
    using CommandReader = std::function<Commands(const std::string&, const std::string&)>;

    explicit BuildInput(const Tree& tree, const CommandReader& read = {});

    const std::set<std::string>& names;
    const std::set<std::string>& links;
    const Texts& texts;
    std::map<std::string, Commands> commands;
    std::optional<std::string> presetMinimum;
  };
  // ---- The files of the settings ----

  inline constexpr std::string_view kSettings = "cmake/settings/";
  inline constexpr std::string_view kCheckPages =
    "https://github.com/Draiget/scfa-re/blob/master/docs/development/build/";
  inline constexpr std::string_view kTargetOwnerPrefix = "SCFA target owner ";
  constexpr const char* kRules = "cmake/settings/rules.cmake";
  constexpr const char* kMarks = "cmake/settings/marks.cmake";
  constexpr const char* kOwners = "cmake/settings/owners.cmake";
  constexpr const char* kExceptions = "cmake/settings/exceptions.cmake";
  constexpr const char* kCodeOwners = ".github/CODEOWNERS";
  constexpr const char* kPresets = "CMakePresets.json";
  constexpr const char* kLeast = "cmake/base/least.cmake";
  /** The first line of the two scripts that bring the right CMake, and so have to run in an older one. */
  constexpr const char* kAnyCMake = "cmake/base/any-cmake.cmake";

  inline bool BringsCMake(
    const std::string& file
  )
  {
    return file == "cmake/launch/scfa.cmake" || file == "cmake/launch/job-tools.cmake";
  }

  // ---- What kind of file ----

  bool IsCMake(const std::string& name);
  /** Whether it is under cmake/, or describes or starts the build from outside of it. */
  bool IsBuildFile(const std::string& name);
  /** Whether it begins with a comment that says its duty. */
  bool HasHead(const std::string& name);
  /** Whether it is C++ of a check that reads the files of the project. */
  bool IsCheck(const std::string& name);
  /** Whether it is one of the C++ files with the tests of the rules. */
  bool IsTest(const std::string& name);

  // ---- Reading ----

  /** The commands of a file, read once for this evaluation. */
  const Commands& CommandsIn(const BuildInput& tree, const std::string& name);

  /** Calls `look(name, commands)` for each CMake file of the build. */
  template <class Look>
  void ForEachCMake(
    const BuildInput& tree,
    const Look& look
  )
  {
    for (const auto& [name, text] : tree.texts) {
      if (IsCMake(name) && IsBuildFile(name)) {
        look(name, CommandsIn(tree, name));
      }
    }
  }

  using RowFields = std::map<std::string, std::vector<std::string>>;

  /** What stands behind each of `keys` in a command, and under "" what comes before the first of them. */
  RowFields FieldsOf(const Command& command, const std::set<std::string>& keys);

  /** The words with one space between them. */
  std::string Joined(const std::vector<std::string>& words);

  /** Whether a mark says no more than the name of the thing: "test", "misc", the name again. */

  // ---- Where a file belongs ----

  /** Whether `pattern`, a file or a folder with `/` at its end, stands for the file `name`. */

  /** The row for a file outside of cmake/: the longest path counts. */
  const std::pair<const std::string, Entry>* EntryOf(const Rows& rows, const std::string& name);

  /** The place of a file's layer, from the bottom up, or -1 for one without. */
  long LayerOf(const Rows& rows, const std::string& name, bool withExceptions = true);

  std::string Normal(const std::string& path);

  /** The file that `word` names in `file`; "" when a variable makes the path or nothing of ours is there. */
  std::string Resolve(const BuildInput& tree, const std::string& file, std::string word);

  /** Whether the command is the first line of a script or project, which takes the least CMake from its row. */
  bool SaysTheLeast(const BuildInput& tree, const std::string& file, const Command& command);

  using BareMarks = std::map<std::string, std::vector<std::pair<std::string, std::string>>>;

  struct BuildFileFacts
  {
    using Scope = FileScope;

    const std::string& name;
    const std::string* text;
    std::span<const Command> commands;
    const std::map<std::string, Marks>& marks;
    const BareMarks& bare;
    bool namesFile;
  };

  struct BuildFileContext
  {
    const BuildFileFacts& file;
    const Entry* entry;
    bool saysLeast;
    Commands embeddedStarts;
  };

  struct BuildFileContexts
  {
    using Scope = TreeScope;
    std::vector<BuildFileContext> files;
  };

  struct BuildTreeFacts
  {
    using Scope = TreeScope;

    const BuildInput& tree;
    const Rows& rows;
    std::span<const std::string_view> typedRules;
    std::span<const CppFile> checks;
    const std::map<std::string_view, SampleCounts>* proof = nullptr;
  };
} // namespace architecture_check
