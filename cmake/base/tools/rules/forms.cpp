// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The form of a file: name, head, kind, constants and length.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "inside.h"

#include <algorithm>
#include <sstream>

namespace rules
{
  namespace
  {
    constexpr long kLines = 400;

    /** Whether a library's own configure wrote the file, into cmake/deps/<library>/generated: it keeps that one's form.
     */
    bool IsMade(
      const std::string& name
    )
    {
      static const std::regex made("cmake/deps/[^/]+/generated/.+");
      return std::regex_match(name, made);
    }

    /** The comment at the beginning, without its marks. */
    std::string HeadOf(
      const std::string& text
    )
    {
      std::string head;
      std::istringstream lines(text);
      for (std::string line; std::getline(lines, line);) {
        if (
          line.starts_with("#!") || line.starts_with("include_guard") || line.contains("/least.cmake\"") ||
          line.contains("/any-cmake.cmake\"")
        ) {
          continue; // what has to be the first line
        }
        const std::size_t from = line.starts_with('#') ? 1 : line.starts_with("//") ? 2 : 0;
        if (from == 0) {
          if (line.empty() && !head.empty()) {
            break;
          }
          if (line.empty()) {
            continue;
          }
          break;
        }
        head += line.substr(from) + "\n";
      }
      return head;
    }

    /** Whether a line of the head is neither the licence nor a link, but some words. */
    bool HasASentence(
      const std::string& head
    )
    {
      std::istringstream lines(head);
      for (std::string line; std::getline(lines, line);) {
        line.erase(0, line.find_first_not_of(' '));
        const bool other = line.starts_with("Copyright") || line.starts_with("SPDX") || line.starts_with("scfa-re: ") ||
          line.starts_with("Engine addition") || line.starts_with("http");
        if (!other && std::ranges::count(line, ' ') >= 2) {
          return true;
        }
      }
      return false;
    }

    void Heads(
      const std::string& name,
      const std::string& text,
      Faults& faults
    )
    {
      const std::string head = HeadOf(text);
      const char* const lacks = !head.contains("SPDX-License-Identifier: ") ? "the licence"
        : !head.contains("docs/development/build/") ? "the link to its section of docs/development/build"
        : !HasASentence(head)                       ? "a sentence on what it answers for"
                                                    : nullptr;
      if (lacks != nullptr) {
        faults.push_back(
          {"form-head",
           name,
           1,
           "head",
           std::string("its head lacks ") + lacks,
           "Write the licence, one sentence on its duty and the link"}
        );
      }
    }

    void Kinds(
      const Tree& tree,
      const Rows& rows,
      const std::string& name,
      const Commands& commands,
      Faults& faults
    )
    {
      const auto* const entry = name.starts_with("cmake/") ? nullptr : EntryOf(rows, name);
      const bool script = std::ranges::any_of(commands, [&](const Command& command) {
        return &command == &commands.front() && SaysTheLeast(tree, name, command);
      });
      const bool table = name.starts_with("cmake/settings/") || name.starts_with("cmake/tests/");
      const bool project = name.ends_with("CMakeLists.txt");
      if (
        entry != nullptr && entry->second.kind != "entry" && entry->second.kind != "script" &&
        entry->second.kind != "module" && entry->second.kind != "table"
      ) {
        faults.push_back(
          {"form-kind",
           kOwners,
           entry->second.line,
           "kind",
           "there is no kind `" + entry->second.kind + "`",
           "Write entry, module, table or script"}
        );
      }
      if (commands.empty() || name == kLeast || name == kAnyCMake) { // that one is the first line of others, and works
                                                                     // there
        return;
      }
      if (table) {
        for (const Command& command : commands) {
          if (!command.name.starts_with("scfa_")) {
            faults.push_back(
              {"form-kind",
               name,
               command.line,
               "work",
               command.name + "(...) in a table, which has rows alone",
               "Give the row what it says, and leave the work to its reader"}
            );
          }
        }
        return;
      }
      if (script && !project) {
        return; // its work is what it is there for
      }
      static const std::set<std::string> definitions{
        "include_guard", "include", "function", "endfunction", "macro", "endmacro", "define_property"
      };
      static const std::set<std::string> calls{
        "include",
        "cmake_minimum_required",
        "project",
        "add_subdirectory",
        "if",
        "elseif",
        "else",
        "endif",
        "return",
        "enable_testing"
      };
      static const std::set<std::string> constants{"set", "list", "string", "option", "unset", "math", "set_property"};
      if (!project && commands.front().name != "include_guard") {
        faults.push_back(
          {"form-kind",
           name,
           commands.front().line,
           "guard",
           "a module without include_guard in its first line",
           "Begin it with include_guard(GLOBAL)"}
        );
      }
      for (const Command& command : commands) {
        if (!command.function.empty() || command.name.starts_with("end")) {
          if (command.name != "endif" || !command.function.empty() || project) {
            continue;
          }
        }
        if (
          project ? calls.contains(command.name) || command.name.starts_with("scfa_")
                  : definitions.contains(command.name)
        ) {
          continue;
        }
        if (!project && constants.contains(command.name)) {
          faults.push_back(
            {"form-constant",
             name,
             command.line,
             "constant",
             command.name + "(" + command.At(0) + " ...) at file level",
             "Let a function give the value: function(scfa_<name> out)"}
          );
        } else {
          faults.push_back(
            {"form-kind",
             name,
             command.line,
             "work",
             command.name + "(...) at file level",
             project ? "Call a function of the layer that does it" : "Put it into a function that somebody calls"}
          );
        }
      }
    }
  } // namespace

  void Forms(
    const Tree& tree,
    const Rows& rows,
    Faults& faults
  )
  {
    static const std::regex good("\\.?[a-z0-9]+(-[a-z0-9]+)*(\\.[a-z0-9]+)*");
    for (const std::string& name : tree.names) {
      const std::string own = name.substr(name.rfind('/') + 1);
      if (
        !IsMade(name) && IsBuildFile(name) && (name.starts_with("cmake/") || own.ends_with(".cmake")) &&
        own != "CMakeLists.txt" && !std::regex_match(own, good)
      ) {
        faults.push_back(
          {"form-name",
           name,
           1,
           "name",
           "its name is not of lower case with hyphens",
           "Name it by its duty; the folder says the layer"}
        );
      }
    }
    for (const auto& [name, text] : tree.texts) {
      if (!IsBuildFile(name) || !HasHead(name) || IsMade(name)) {
        continue;
      }
      Heads(name, text, faults);
      if (IsCMake(name)) {
        Kinds(tree, rows, name, CommandsIn(tree, name), faults);
      }
      const long lines = static_cast<long>(std::ranges::count(text, '\n'));
      if (lines > kLines) {
        faults.push_back(
          {"form-length",
           name,
           static_cast<int>(kLines),
           "lines=" + std::to_string(lines),
           "it has " + std::to_string(lines) + " lines, and " + std::to_string(kLines) + " are the most",
           "Give one of its parts a file of its own"}
        );
      }
    }
  }
} // namespace rules
