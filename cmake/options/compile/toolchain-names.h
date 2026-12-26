// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// How a command and the text of a source count for the cache of compiled code, whatever folders this computer has.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

/* Read by compile.h. LLVM, Microsoft's library and the SDK lie in another folder on each; an object has names for them
 * (scfa_names_without_folders, cmake/options/compile/compiler-cache.cmake), and here they count by the same names,
 * so that a computer finds what another one has compiled.
 * https://github.com/Draiget/scfa-re/blob/master/docs/reference/SWITCHES.md#compiler-cache
*/

#pragma once

#include <algorithm>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

namespace scfa::compile
{
  using Words = std::vector<std::string>;

  /** Whether <word> is the option <name> of clang-cl, which takes either sign before it. */
  inline bool IsClOption(
    std::string_view word,
    std::string_view name
  )
  {
    return (word.starts_with('-') || word.starts_with('/')) && word.substr(1).starts_with(name);
  }

  /** A folder of LLVM, of Microsoft's library or of the SDK, which is another one on each computer, and the name that an
   * object has for it: cmake/options/compile/compiler-cache.cmake gives them to -ffile-prefix-map. */
  struct Named
  {
    std::string folder;
    std::string name;
  };

  /** What <word> gives to -ffile-prefix-map, when that is a whole path. */
  inline std::optional<Named> NamedBy(
    std::string_view word,
    bool windows
  )
  {
    const std::string_view option = windows ? "clang:-ffile-prefix-map=" : "ffile-prefix-map=";
    const std::size_t equal = word.rfind('=');
    if (!IsClOption(word, option) || equal <= option.size()) {
      return {};
    }
    const std::string_view folder = word.substr(option.size() + 1, equal - option.size() - 1);
    if (!(folder.starts_with('/') || folder.substr(std::min<std::size_t>(folder.size(), 1)).starts_with(':'))) {
      return {};
    }
    return Named{std::string(folder), std::string(word.substr(equal + 1))};
  }

  /** Whether the word at <at> says where this computer has its compiler, library and SDK. ccache would count the folders,
   * and no other computer would find the object. What lies in them counts: it is in the text of each source. */
  inline bool IsOfThisComputer(
    const Words& command,
    std::size_t at,
    bool windows
  )
  {
    const auto names = [&](std::size_t which) {
      return windows && (IsClOption(command[which], "vctoolsdir") || IsClOption(command[which], "winsdkdir"));
    };
    return NamedBy(command[at], windows) || names(at) || (at > 0 && names(at - 1));
  }

  /** <command> of ccache with the words that ForTheCache kept from it. */
  inline Words WithThisComputer(
    Words command,
    const Words& given,
    bool windows
  )
  {
    Words own;
    for (std::size_t at = 0; at < given.size(); ++at) {
      if (IsOfThisComputer(given, at, windows)) {
        own.push_back(given[at]);
      }
    }
    command.insert(command.begin() + 1, own.begin(), own.end());
    return command;
  }

  /** <path> as the object names it: the compiler takes the last name that fits, and compares each letter. */
  inline std::string AsNamed(
    const std::string& path,
    const std::vector<Named>& folders
  )
  {
    for (const Named& one : folders | std::views::reverse) {
      if (path.starts_with(one.folder)) {
        return one.name + path.substr(one.folder.size());
      }
    }
    return path;
  }

  /** AsNamed for a word of a command, also for the folder of an option that says where headers are looked for. In a
   * definition a folder is a part of the program and counts as it is. */
  inline std::string WordAsNamed(
    const std::string& word,
    const std::vector<Named>& folders
  )
  {
    for (const std::string_view option : {"-I", "/I", "-imsvc", "/imsvc", "-external:I", "/external:I", "-isystem"}) {
      if (word.starts_with(option)) {
        return std::string(option) + AsNamed(word.substr(option.size()), folders);
      }
    }
    return AsNamed(word, folders);
  }
} // namespace scfa::compile
