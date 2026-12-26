// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The old ways of CMake, each with what took its place. What CMake finds by itself is not asked here.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#old-ways
#include "inside.h"

namespace rules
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
      static const std::regex flags(
        "CMAKE_((C|CXX|OBJC|OBJCXX|RC|ASM)_FLAGS(_[A-Z]+)?|(EXE|SHARED|MODULE|STATIC)_LINKER_FLAGS(_[A-Z]+)?)"
      );
      if (commands.contains(command.name)) {
        return command.name;
      }
      const std::string to = command.name == "set"           ? command.At(0)
        : command.name == "string" || command.name == "list" ? command.At(1)
                                                             : "";
      const bool first = to.ends_with("_INIT"); // for a toolchain file, which CMake reads before any target is there
      return !first && std::regex_match(to, flags) ? to : "";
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
      static const std::regex compares(
        "(STR)?(EQUAL|LESS|GREATER)(_EQUAL)?|MATCHES|VERSION_[A-Z_]+|IN_LIST|PATH_EQUAL"
      );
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
          if (!std::regex_match(command.At(at), compares)) {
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
  } // namespace

  void Ways(
    const Tree& tree,
    Faults& faults
  )
  {
    static const std::regex folders("(^|[^A-Z_])CMAKE_(SOURCE|BINARY)_DIR($|[^A-Z_])");
    // CMake sets each of these only where it holds: elsewhere there is no such variable.
    static const std::regex flags(
      R"(\$\{(ANDROID|APPLE|BSD|CYGWIN|IOS|LINUX|MINGW|MSVC|UNIX|WIN32|XCODE|CMAKE_CROSSCOMPILING|CMAKE_HOST_(APPLE|LINUX|UNIX|WIN32))\})"
    );
    static const std::regex sources(R"(\*[^/]*\.(c|cc|cpp|cxx|h|hpp|inl|m|mm)$)");
    static const std::set<std::string> finds{"find_file", "find_library", "find_package", "find_path", "find_program"};
    static const std::set<std::string> links{"INTERFACE", "PRIVATE", "PUBLIC"};
    ForEachCMake(tree, [&](const std::string& name, const Commands& commands) {
      const bool script =
        !commands.empty() && SaysTheLeast(tree, name, commands.front()) && !name.ends_with("CMakeLists.txt");
      std::set<std::string> perhaps;
      for (const Command& command : commands) {
        const auto old =
          [&](const char* rule, const std::string& what, const std::string& found, const std::string& next) {
          faults.push_back({rule, name, command.line, what, found, next});
        };
        if (const std::string what = ComparedByName(command, perhaps); !what.empty() && !IsForALibrary(name)) {
          old(
            "way-empty",
            what,
            command.name + "(" + what + " ...) compares what get_property may have left unset",
            "Write \"${" + what + "}\" with its quotes"
          );
        }
        if (command.name == "get_filename_component") {
          old("way-path", command.name, command.name + "(...)", "Take it apart with cmake_path");
        }
        if (command.Has(folders)) {
          old(
            "way-folder",
            "folder",
            "CMAKE_SOURCE_DIR or CMAKE_BINARY_DIR in " + command.name + "(...)",
            "Write PROJECT_SOURCE_DIR or PROJECT_BINARY_DIR; before project() the current one"
          );
        }
        if (!script && command.Has(flags)) { // a script can get one from who starts it
          old(
            "way-flag",
            "flag",
            "the value of a flag of CMake that only some systems have in " + command.name + "(...)",
            "Ask with if(APPLE), or write a generator expression: $<PLATFORM_ID:Darwin>"
          );
        }
        if (command.name == "target_link_libraries" && !links.contains(command.At(1))) {
          old(
            "way-link",
            command.At(0),
            command.At(0) + " is linked without saying for whom",
            "Write PRIVATE, PUBLIC or INTERFACE before the libraries"
          );
        }
        if (finds.contains(command.name) && !Says(command, {"OPTIONAL", "REQUIRED"})) {
          old(
            "way-find",
            command.name,
            command.name + "(" + command.At(0) + " ...) does not say what happens without it",
            "Write REQUIRED; or OPTIONAL, and say with scfa_instead what is taken then"
          );
        }
        if (command.name == "macro") {
          old(
            "way-macro",
            command.At(0),
            "macro(" + command.At(0) + " ...)",
            "Write a function; one that has to act for its caller needs a row that says why"
          );
        }
        if (const std::string what = ForAFolder(command); !what.empty() && !IsForALibrary(name)) {
          old(
            "way-option",
            what,
            what + " for a whole folder",
            "Give it to the targets that need it, from a row of cmake/settings"
          );
        }
        if (
          command.name == "file" && command.At(0).starts_with("GLOB") && !script && command.Has(sources) &&
          !Says(command, {"CONFIGURE_DEPENDS"}) && !IsForALibrary(name)
        ) {
          old(
            "way-list",
            "sources",
            "a pattern that lists sources",
            "Name each source, or write CONFIGURE_DEPENDS: then a new one is seen"
          );
        }
        if (command.name == "cmake_diagnostic" && Says(command, {"IGNORE", "WARN"}) && !IsForALibrary(name)) {
          old("way-silence", command.At(1), command.At(1) + " is made weaker", "Cure what it tells");
        }
        if (command.name == "set_tests_properties" || command.name == "set_property") {
          for (std::size_t at = 0; at + 1 < command.words.size(); ++at) {
            const std::string property = command.At(at);
            const std::string value = command.At(at + 1);
            const bool left_out = property == "SKIP_RETURN_CODE" || property == "DISABLED";
            if (left_out || (property == "SKIP_REGULAR_EXPRESSION" && value != "skipped: ")) {
              old(
                "way-skip",
                property,
                "a test may be left out by " + property + " " + value,
                "Let the test print \"skipped: <why>\", give it SKIP_REGULAR_EXPRESSION \"skipped: \" and a row in "
                "tests/skipped.txt"
              );
            }
          }
        }
      }
    });
  }
} // namespace rules
