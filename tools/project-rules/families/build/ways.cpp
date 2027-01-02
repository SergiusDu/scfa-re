// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The old ways of CMake, each with what took its place. What CMake finds by itself is not asked here.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#old-ways
#include "text-rules.h"

#include <array>

namespace architecture_check
{
  namespace
  {
    /** Whether a word of the command is one of `words`. */
    bool Says(
      const Command& command,
      const std::set<std::string>& words
    )
    {
      for (std::size_t at = 0; at < command.words.size(); ++at) {
        if (words.contains(command.At(at))) {
          return true;
        }
      }
      return false;
    }

    /** Whether the file is for the library in cmake/deps, whose own ways are not ours to change. */
    bool IsForALibrary(
      const std::string& name
    )
    {
      return name.starts_with("cmake/deps/");
    }

    bool Upper(
      const char c
    )
    {
      return c >= 'A' && c <= 'Z';
    }

    bool FolderFlag(
      const std::string_view name
    )
    {
      static constexpr std::array flags{
        "CMAKE_C_FLAGS",
        "CMAKE_CXX_FLAGS",
        "CMAKE_OBJC_FLAGS",
        "CMAKE_OBJCXX_FLAGS",
        "CMAKE_RC_FLAGS",
        "CMAKE_ASM_FLAGS",
        "CMAKE_EXE_LINKER_FLAGS",
        "CMAKE_SHARED_LINKER_FLAGS",
        "CMAKE_MODULE_LINKER_FLAGS",
        "CMAKE_STATIC_LINKER_FLAGS"
      };
      return !name.ends_with("_INIT") && std::ranges::any_of(flags, [&](const std::string_view flag) {
        if (!name.starts_with(flag)) {
          return false;
        }
        const auto suffix = name.substr(flag.size());
        return suffix.empty() ||
          (suffix.size() > 1 && suffix.front() == '_' && std::ranges::all_of(suffix.substr(1), Upper));
      });
    }

    bool Comparison(
      std::string_view word
    )
    {
      if (word.starts_with("VERSION_")) {
        word.remove_prefix(8);
        return !word.empty() && std::ranges::all_of(word, [](const char c) {
          return Upper(c) || c == '_';
        });
      }
      if (word == "MATCHES" || word == "IN_LIST" || word == "PATH_EQUAL") {
        return true;
      }
      if (word.starts_with("STR")) {
        word.remove_prefix(3);
      }
      if (word.ends_with("_EQUAL")) {
        word.remove_suffix(6);
      }
      return word == "EQUAL" || word == "LESS" || word == "GREATER";
    }

    bool FolderReference(
      const std::string_view word
    )
    {
      const auto boundary = [](const char c) {
        return !Upper(c) && c != '_';
      };
      for (const std::string_view name : {"CMAKE_SOURCE_DIR", "CMAKE_BINARY_DIR"}) {
        for (auto at = word.find(name); at != std::string_view::npos; at = word.find(name, at + 1)) {
          const auto end = at + name.size();
          if ((at == 0 || boundary(word[at - 1])) && (end == word.size() || boundary(word[end]))) {
            return true;
          }
        }
      }
      return false;
    }

    bool FlagReference(
      const std::string_view word
    )
    {
      static constexpr std::array flags{
        "ANDROID",
        "APPLE",
        "BSD",
        "CYGWIN",
        "IOS",
        "LINUX",
        "MINGW",
        "MSVC",
        "UNIX",
        "WIN32",
        "XCODE",
        "CMAKE_CROSSCOMPILING",
        "CMAKE_HOST_APPLE",
        "CMAKE_HOST_LINUX",
        "CMAKE_HOST_UNIX",
        "CMAKE_HOST_WIN32"
      };
      for (auto at = word.find("${"); at != std::string_view::npos; at = word.find("${", at + 2)) {
        const auto end = word.find('}', at + 2);
        if (end == std::string_view::npos) {
          break;
        }
        if (std::ranges::find(flags, word.substr(at + 2, end - at - 2)) != flags.end()) {
          return true;
        }
      }
      return false;
    }

    bool SourceGlob(
      const std::string_view word
    )
    {
      const auto slash = word.rfind('/');
      const auto name = slash == std::string_view::npos ? word : word.substr(slash + 1);
      static constexpr std::array extensions{".c", ".cc", ".cpp", ".cxx", ".h", ".hpp", ".inl", ".m", ".mm"};
      return name.contains('*') && std::ranges::any_of(extensions, [&](const auto extension) {
        return name.ends_with(extension);
      });
    }

    bool HasWord(
      const Command& command,
      const auto& matches
    )
    {
      return std::ranges::any_of(command.words, [&](const Word& word) {
        return matches(word.text);
      });
    }

    /** What the call changes for a whole folder, or "". */
    std::string ForAFolder(
      const Command& command
    )
    {
      static const std::set<std::string> commands{
        "add_compile_definitions",
        "add_compile_options",
        "add_definitions",
        "add_link_options",
        "include_directories",
        "link_directories",
        "link_libraries"
      };
      if (commands.contains(command.name)) {
        return command.name;
      }
      const std::string to = command.name == "set"           ? command.At(0)
        : command.name == "string" || command.name == "list" ? command.At(1)
                                                             : "";
      return FolderFlag(to) ? to : "";
    }

    /**
     * Follows the variables that get_property leaves unset when nobody has set the property, and says which of them
     * this command compares by its name: `if(x STREQUAL "")` is false then, as CMake takes the word x itself.
     */
    std::string ComparedByName(
      const Command& command,
      std::set<std::string>& perhaps
    )
    {
      static const std::set<std::string> asks{"get_cmake_property", "get_directory_property", "get_property"};
      static const std::set<std::string> begins{"endfunction", "endmacro", "function", "macro"};
      if (begins.contains(command.name)) {
        perhaps.clear();
      } else if (asks.contains(command.name)) {
        const std::string last = command.words.empty() ? "" : command.words.back().text;
        if (last != "SET" && last != "DEFINED") { // these two always answer
          perhaps.insert(command.At(0));
        }
      } else if (command.name == "set") {
        perhaps.erase(command.At(0));
      } else if (command.name == "if" || command.name == "elseif" || command.name == "while") {
        // A word in quotes is itself and no variable.
        const auto by_name = [&](const std::size_t at) {
          const Word& word = command.words[at];
          return !word.quoted && perhaps.contains(word.text);
        };
        for (std::size_t at = 1; at + 1 < command.words.size(); ++at) {
          if (!Comparison(command.At(at))) {
            continue;
          }
          if (by_name(at - 1)) {
            return command.At(at - 1);
          }
          if (command.At(at) != "MATCHES" && command.At(at) != "IN_LIST" && by_name(at + 1)) {
            return command.At(at + 1);
          }
        }
      }
      return "";
    }

    bool HasFindFallback(
      const Command& find,
      const std::span<const Command> after
    )
    {
      const auto result = find.At(0);
      const auto used = [&](const Word& word) {
        const std::string_view value = word.text;
        if (value.starts_with("${") && value.ends_with('}')) {
          const auto name = value.substr(2, value.size() - 3);
          return name == result || name == result + "_FOUND" ||
            (name.starts_with(result + '_') && name.ends_with("_FOUND"));
        }
        return !word.quoted &&
          (value == result || value == result + "_FOUND" ||
           (value.starts_with(result + '_') && value.ends_with("_FOUND")));
      };
      for (std::size_t at = 0; at + 1 < after.size(); ++at) {
        const auto& command = after[at];
        if (command.function != find.function || (command.name == find.name && command.At(0) == result)) {
          break;
        }
        if (
          (command.name == "if" || command.name == "elseif") && std::ranges::any_of(command.words, used) &&
          after[at + 1].name != "endif"
        ) {
          return true;
        }
      }
      return false;
    }

    void JudgeWayWithContext(
      const BuildFileFacts& file,
      const std::string_view rule,
      Faults& faults,
      const bool script
    )
    {
      static const std::set<std::string> finds{
        "find_file", "find_library", "find_package", "find_path", "find_program"
      };
      static const std::set<std::string> links{"INTERFACE", "PRIVATE", "PUBLIC"};
      if (!IsCMake(file.name)) {
        return;
      }
      const auto& name = file.name;
      std::set<std::string> perhaps;
      for (const Command& command : file.commands) {
        const auto old = [&](const std::string& what, const std::string& found, const std::string& next) {
          faults.push_back({std::string(rule), name, command.line, what, found, next});
        };
        if (
          const std::string what = rule == "way-empty" ? ComparedByName(command, perhaps) : "";
          !what.empty() && !IsForALibrary(name)
        ) {
          old(
            what,
            command.name + "(" + what + " ...) compares what get_property may have left unset",
            "Write \"${" + what + "}\" with its quotes"
          );
        }
        if (rule == "way-path" && command.name == "get_filename_component") {
          old(command.name, command.name + "(...)", "Take it apart with cmake_path");
        }
        if (rule == "way-folder" && HasWord(command, FolderReference)) {
          old(
            "folder",
            "CMAKE_SOURCE_DIR or CMAKE_BINARY_DIR in " + command.name + "(...)",
            "Write PROJECT_SOURCE_DIR or PROJECT_BINARY_DIR; before project() the current one"
          );
        }
        if (rule == "way-flag" && !script && HasWord(command, FlagReference)) {
          old(
            "flag",
            "the value of a flag of CMake that only some systems have in " + command.name + "(...)",
            "Ask with if(APPLE), or write a generator expression: $<PLATFORM_ID:Darwin>"
          );
        }
        if (rule == "way-link" && command.name == "target_link_libraries" && !links.contains(command.At(1))) {
          old(
            command.At(0),
            command.At(0) + " is linked without saying for whom",
            "Write PRIVATE, PUBLIC or INTERFACE before the libraries"
          );
        }
        if (
          rule == "way-find" && finds.contains(command.name) && !Says(command, {"REQUIRED"}) &&
          (!Says(command, {"OPTIONAL"}) ||
           !HasFindFallback(
             command, file.commands.subspan(static_cast<std::size_t>(&command - file.commands.data()) + 1)
           ))
        ) {
          old(
            command.name,
            command.name + "(" + command.At(0) + " ...) does not say what happens without it",
            "Write REQUIRED; or OPTIONAL, and say with scfa_instead what is taken then"
          );
        }
        if (rule == "way-macro" && command.name == "macro") {
          old(
            command.At(0),
            "macro(" + command.At(0) + " ...)",
            "Write a function; one that has to act for its caller needs a row that says why"
          );
        }
        if (
          const std::string what = rule == "way-option" ? ForAFolder(command) : "";
          !what.empty() && !IsForALibrary(name)
        ) {
          old(what, what + " for a whole folder", "Give it to the targets that need it, from a row of cmake/settings");
        }
        if (
          rule == "way-list" && command.name == "file" && command.At(0).starts_with("GLOB") && !script &&
          HasWord(command, SourceGlob) && !Says(command, {"CONFIGURE_DEPENDS"}) && !IsForALibrary(name)
        ) {
          old(
            "sources",
            "a pattern that lists sources",
            "Name each source, or write CONFIGURE_DEPENDS: then a new one is seen"
          );
        }
        if (
          rule == "way-silence" && command.name == "cmake_diagnostic" && Says(command, {"IGNORE", "WARN"}) &&
          !IsForALibrary(name)
        ) {
          old(command.At(1), command.At(1) + " is made weaker", "Cure what it tells");
        }
        if (rule == "way-skip" && (command.name == "set_tests_properties" || command.name == "set_property")) {
          for (std::size_t at = 0; at + 1 < command.words.size(); ++at) {
            const std::string property = command.At(at);
            const std::string value = command.At(at + 1);
            const bool left_out = property == "SKIP_RETURN_CODE" || property == "DISABLED";
            if (left_out || (property == "SKIP_REGULAR_EXPRESSION" && value != "skipped: ")) {
              old(
                property,
                "a test may be left out by " + property + " " + value,
                "Let the test print \"skipped: <why>\", give it SKIP_REGULAR_EXPRESSION \"skipped: \" and a name in "
                "tests/launch/SkipRules.cpp"
              );
            }
          }
        }
      }
    }
  } // namespace

  void JudgeWay(
    const BuildFileFacts& file,
    const std::string_view rule,
    Faults& faults
  )
  {
    JudgeWayWithContext(file, rule, faults, false);
  }

  void JudgeContextWay(
    const BuildFileContext& context,
    const std::string_view rule,
    Faults& faults
  )
  {
    JudgeWayWithContext(
      context.file, rule, faults, context.saysLeast && !context.file.name.ends_with("CMakeLists.txt")
    );
  }
} // namespace architecture_check
