// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Selects the operands that identify an existing CMake breach across edits.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#exceptions-for-new-code
#pragma once

#include "../facts/commands.h"
#include "../core/rule.h"

#include <array>

namespace architecture_check
{
  inline void AppendIdentityField(std::string& record, const std::string_view field)
  {
    record += std::to_string(field.size()) + ":";
    record += field;
  }

  inline void AppendCMakeBreachIdentity(std::string& record, const Command& command, const Fault& breach)
  {
    const auto word = [&](std::size_t index) {
      if (index < command.words.size()) {
        AppendIdentityField(record, command.words[index].quoted ? "quoted" : "unquoted");
        AppendIdentityField(record, command.words[index].text);
      }
    };
    const auto token = [&](std::size_t index) -> std::string_view {
      return index < command.words.size() ? command.words[index].text : std::string_view{};
    };
    AppendIdentityField(record, command.function);
    AppendIdentityField(record, command.name);
    if (breach.rule == "path-computed" && !breach.operand.empty()) {
      AppendIdentityField(record, breach.operand);
      return;
    }
    if (breach.rule == "form-constant") {
      if (command.name == "set" || command.name == "unset" || command.name == "option") {
        word(0);
        return;
      }
      if (command.name == "math" || command.name == "list") {
        word(0);
        word(1);
        constexpr std::array listResults{
          std::string_view("LENGTH"), std::string_view("GET"), std::string_view("JOIN"),
          std::string_view("SUBLIST"), std::string_view("FIND")
        };
        if (std::ranges::find(listResults, token(0)) != listResults.end() && !command.words.empty()) {
          word(command.words.size() - 1);
        }
        if (token(0) == "POP_FRONT" || token(0) == "POP_BACK") {
          for (std::size_t at = 2; at < command.words.size(); ++at) {
            word(at);
          }
        }
        for (std::size_t at = 2; at + 1 < command.words.size(); ++at) {
          if (token(at) == "OUTPUT_VARIABLE") {
            word(at + 1);
          }
        }
        return;
      }
    }
    if (command.name == "configure_file") {
      word(0);
      word(1);
      return;
    }
    if (command.name == "file" && (token(0) == "WRITE" || token(0) == "APPEND")) {
      word(0);
      word(1);
      return;
    }
    if (command.name == "add_executable" || command.name == "add_library" || command.name == "add_custom_target") {
      word(0);
      if (command.name != "add_custom_target") {
        return;
      }
    }
    if (command.name == "add_custom_command" || command.name == "add_custom_target" ||
        command.name == "execute_process") {
      constexpr std::array scriptOptions{
        std::string_view("-P"), std::string_view("-c"), std::string_view("-m"),
        std::string_view("/c"), std::string_view("--build"), std::string_view("--target")
      };
      constexpr std::array boundaries{
        std::string_view("COMMAND"), std::string_view("TARGET"), std::string_view("OUTPUT"),
        std::string_view("DEPENDS"), std::string_view("BYPRODUCTS"), std::string_view("WORKING_DIRECTORY"),
        std::string_view("RESULT_VARIABLE"), std::string_view("RESULTS_VARIABLE"), std::string_view("TIMEOUT"),
        std::string_view("OUTPUT_VARIABLE"), std::string_view("ERROR_VARIABLE"), std::string_view("INPUT_FILE"),
        std::string_view("OUTPUT_FILE"), std::string_view("ERROR_FILE"), std::string_view("VERBATIM"),
        std::string_view("COMMENT"), std::string_view("COMMAND_EXPAND_LISTS"), std::string_view("APPEND")
      };
      const auto isBoundary = [&](const std::size_t index) {
        return !command.words[index].quoted && std::ranges::find(boundaries, token(index)) != boundaries.end();
      };
      if (command.name == "execute_process" && !command.words.empty() && !isBoundary(0)) {
        for (std::size_t at = 0; at < command.words.size() && !isBoundary(at); ++at) {
          word(at);
        }
      }
      for (std::size_t at = 0; at < command.words.size(); ++at) {
        if (!isBoundary(at)) {
          continue;
        }
        if (token(at) == "TARGET") {
          word(at);
          word(++at);
          const auto event = token(at + 1);
          if (event == "PRE_BUILD" || event == "PRE_LINK" || event == "POST_BUILD") {
            word(++at);
          }
        } else if (token(at) == "OUTPUT") {
          word(at);
          while (at + 1 < command.words.size() && !isBoundary(at + 1)) {
            word(++at);
          }
        } else if (token(at) == "COMMAND") {
          word(at);
          word(++at);
          for (; at + 1 < command.words.size() && !isBoundary(at + 1); ++at) {
            const auto argument = token(at + 1);
            if (std::ranges::find(scriptOptions, argument) != scriptOptions.end()) {
              word(++at);
              word(++at);
            } else if (
              !argument.starts_with('-') &&
              (argument.ends_with(".cmake") || argument.ends_with(".sh") || argument.ends_with(".py") ||
               argument.ends_with(".ps1") || argument.ends_with(".cmd") || argument.ends_with(".bat"))
            ) {
              word(at + 1);
            }
          }
        }
      }
      return;
    }
    for (std::size_t at = 0; at < command.words.size(); ++at) {
      word(at);
    }
  }
} // namespace architecture_check
