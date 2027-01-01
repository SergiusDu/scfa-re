// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The form of a file: name, head, kind, constants and length.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "text-rules.h"

#include <algorithm>
#include <sstream>

namespace architecture_check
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
      constexpr std::string_view prefix = "cmake/deps/";
      constexpr std::string_view generated = "/generated/";
      if (!name.starts_with(prefix)) {
        return false;
      }
      const auto slash = name.find('/', prefix.size());
      return slash != std::string::npos && slash > prefix.size() &&
        std::string_view(name).substr(slash).starts_with(generated) && slash + generated.size() < name.size();
    }

    bool FileName(
      std::string_view name
    )
    {
      if (name.starts_with('.')) {
        name.remove_prefix(1);
      }
      bool afterDot = false;
      bool hasWord = false;
      for (const char c : name) {
        if (AsciiDigit(c) || (c >= 'a' && c <= 'z')) {
          hasWord = true;
        } else if (hasWord && (c == '.' || (c == '-' && !afterDot))) {
          afterDot = afterDot || c == '.';
          hasWord = false;
        } else {
          return false;
        }
      }
      return hasWord;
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
      const BuildFileContext& context,
      const std::string_view rule,
      Faults& faults
    )
    {
      const auto& name = context.file.name;
      const auto* entry = context.entry;
      const auto commands = context.file.commands;
      const bool script = context.saysLeast;
      const bool kind = rule == "form-kind";
      const bool table = name.starts_with("cmake/settings/") || name.starts_with("cmake/tests/");
      const bool project = name.ends_with("CMakeLists.txt");
      if (
        kind && entry != nullptr && entry->kind != "entry" && entry->kind != "script" && entry->kind != "module" &&
        entry->kind != "table" && !(entry->kind == "orchestrator" && name == "CMakeLists.txt")
      ) {
        faults.push_back(
          {"form-kind",
           kOwners,
           entry->line,
           "kind",
           "there is no kind `" + entry->kind + "`",
           "Write entry, module, table or script, or orchestrator for the root project"}
        );
      }
      if (commands.empty() || name == kLeast || name == kAnyCMake) { // that one is the first line of others, and works
                                                                     // there
        return;
      }
      if (table) {
        for (const Command& command : commands) {
          if (kind && !command.name.starts_with("scfa_")) {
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
      if (kind && !project && commands.front().name != "include_guard") {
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
        if (entry != nullptr && entry->kind == "orchestrator") {
          if (
            kind && !calls.contains(command.name) && command.name != "enable_language" && command.name != "foreach" &&
            command.name != "endforeach" && !command.name.starts_with("scfa_")
          ) {
            faults.push_back(
              {"form-kind",
               name,
               command.line,
               "work",
               command.name + "(...) does work in the root orchestrator",
               "Move it into the layer that owns it and call that layer here"}
            );
          }
          continue;
        }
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
          if (kind) {
            continue;
          }
          faults.push_back(
            {"form-constant",
             name,
             command.line,
             "constant",
             command.name + "(" + command.At(0) + " ...) at file level",
             "Let a function give the value: function(scfa_<name> out)"}
          );
        } else if (kind) {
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

  void JudgeForm(
    const BuildFileFacts& file,
    const std::string_view rule,
    Faults& faults
  )
  {
    const auto& name = file.name;
    if (IsMade(name) || !IsBuildFile(name)) {
      return;
    }
    if (rule == "form-name") {
      const std::string own = name.substr(name.rfind('/') + 1);
      if (
        file.namesFile && (name.starts_with("cmake/") || own.ends_with(".cmake")) && own != "CMakeLists.txt" &&
        !FileName(own)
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
      return;
    }
    if (file.text == nullptr || !HasHead(name)) {
      return;
    }
    if (rule == "form-head") {
      Heads(name, *file.text, faults);
    } else if (rule == "form-length") {
      const long lines = static_cast<long>(std::ranges::count(*file.text, '\n'));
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

  void JudgeContextForm(
    const BuildFileContext& context,
    const std::string_view rule,
    Faults& faults
  )
  {
    if (context.file.text != nullptr && IsCMake(context.file.name) && !IsMade(context.file.name)) {
      Kinds(context, rule, faults);
    }
  }
} // namespace architecture_check
