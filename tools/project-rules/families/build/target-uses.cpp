// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The target operands of CMake commands and generator expressions.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "uses.h"

#include "build-input.h"

#include <ranges>

namespace architecture_check
{
  namespace
  {
    std::size_t ListSeparator(
      const std::string_view word,
      const char separator
    )
    {
      std::size_t depth = 0;
      for (std::size_t at = 0; at < word.size(); ++at) {
        if (word.substr(at).starts_with("$<")) {
          ++depth;
          ++at;
        } else if (word[at] == '>' && depth != 0) {
          --depth;
        } else if (word[at] == separator && depth == 0) {
          return at;
        }
      }
      return word.size();
    }

    template <class Visit>
    void Items(
      std::string_view word,
      const char separator,
      const Visit& visit
    )
    {
      while (!word.empty()) {
        const auto end = ListSeparator(word, separator);
        visit(word.substr(0, end));
        word.remove_prefix(std::min(end + 1, word.size()));
      }
    }

    template <class Visit>
    void TargetValue(std::string_view word, bool isLink, const Visit& visit);

    template <class Visit>
    void Expression(
      const std::string_view body,
      const std::string_view expression,
      const bool isLink,
      const Visit& visit
    )
    {
      const auto colon = ListSeparator(body, ':');
      if (colon == body.size()) {
        if (isLink) {
          visit(expression);
        }
        return;
      }
      const auto op = body.substr(0, colon);
      auto arguments = body.substr(colon + 1);
      const auto comma = ListSeparator(arguments, ',');
      if (op.starts_with("TARGET_") && op != "TARGET_POLICY") {
        if (op != "TARGET_PROPERTY" || comma != arguments.size()) {
          TargetValue(arguments.substr(0, comma), true, visit);
        }
        if (isLink && (op == "TARGET_PROPERTY" || op == "TARGET_GENEX_EVAL")) {
          visit(expression);
        }
      } else if (op == "LINK_LIBRARY" || op == "LINK_GROUP" || op == "IF") {
        TargetValue(arguments.substr(0, comma), false, visit);
        arguments.remove_prefix(std::min(comma + 1, arguments.size()));
        Items(arguments, ',', [&](const auto item) {
          TargetValue(item, isLink, visit);
        });
      } else if (
        op == "LINK_ONLY" || op == "COMPILE_ONLY" || op == "BUILD_INTERFACE" || op == "BUILD_LOCAL_INTERFACE" ||
        op == "INSTALL_INTERFACE" || op.starts_with("$<") || op == "0" || op == "1"
      ) {
        TargetValue(op, false, visit);
        Items(arguments, ';', [&](const auto item) {
          TargetValue(item, isLink, visit);
        });
      } else {
        if (isLink) {
          visit(expression);
        }
        TargetValue(arguments, false, visit);
      }
    }

    template <class Visit>
    void TargetValue(
      const std::string_view word,
      const bool isLink,
      const Visit& visit
    )
    {
      auto at = word.find("$<");
      if (isLink && (at == std::string_view::npos || word.substr(0, at).contains('$'))) {
        visit(word);
      }
      while (at != std::string_view::npos) {
        const auto rest = word.substr(at + 2);
        const auto end = ListSeparator(rest, '>');
        if (end == rest.size()) {
          break;
        }
        Expression(rest.substr(0, end), word.substr(at, end + 3), isLink, visit);
        at = word.find("$<", at + end + 3);
      }
    }

    template <class Visit>
    void TargetOperands(
      const Command& command,
      const Visit& visit
    )
    {
      const auto& name = command.name;
      const auto at = [&](const std::size_t pos) {
        return pos < command.words.size() ? std::string_view(command.words[pos].text) : std::string_view{};
      };
      const auto operands = [&](const std::size_t first, const std::string_view stops) {
        for (std::size_t index = first; index < command.words.size(); ++index) {
          const auto word = at(index);
          if (!word.empty() && stops.contains("|" + std::string(word) + "|")) {
            break;
          }
          Items(word, ';', [&](const auto item) {
            TargetValue(item, true, visit);
          });
        }
      };
      if (name == "target_link_libraries" || name == "add_dependencies") {
        operands(0, "");
      } else if (name.starts_with("target_") && name != "target_link_libraries") {
        TargetValue(at(0), true, visit);
        for (std::size_t index = 1; index < command.words.size(); ++index) {
          TargetValue(at(index), false, visit);
        }
      } else if (name == "set_target_properties") {
        operands(0, "|PROPERTIES|");
      } else if (name == "set_property" && at(0) == "TARGET") {
        operands(1, "|APPEND|APPEND_STRING|PROPERTY|");
      } else if (name == "get_target_property" || (name == "add_custom_command" && at(0) == "TARGET")) {
        TargetValue(at(1), true, visit);
      } else if (name == "get_property" && at(1) == "TARGET") {
        TargetValue(at(2), true, visit);
      } else if (DeclaresTarget(name) && at(1) == "ALIAS") {
        TargetValue(at(2), true, visit);
      } else if (name == "if" || name == "elseif") {
        for (std::size_t index = 0; index + 1 < command.words.size(); ++index) {
          if (
            at(index) == "TARGET" && !command.words[index].quoted &&
            (index == 0 || at(index - 1) == "NOT" || at(index - 1) == "AND" || at(index - 1) == "OR")
          ) {
            TargetValue(at(index + 1), true, visit);
          }
        }
      } else if (name == "scfa_step" || name == "add_custom_command" || name == "add_custom_target") {
        bool dependencies = false;
        for (std::size_t index = 1; index < command.words.size(); ++index) {
          const auto previous = at(index - 1);
          if ((previous == "AFTER" || previous == "COMMAND") && !command.words[index - 1].quoted) {
            TargetValue(at(index), true, visit);
          } else if (name == "scfa_step") {
            if (previous != "DOES" && previous != "BECAUSE") {
              TargetValue(at(index), false, visit);
            }
          } else {
            if (
              !command.words[index].quoted &&
              (at(index) == "DEPENDS" || at(index) == "COMMAND" || at(index) == "COMMENT" ||
               at(index) == "WORKING_DIRECTORY" || at(index) == "VERBATIM" || at(index) == "BYPRODUCTS")
            ) {
              dependencies = at(index) == "DEPENDS";
            } else {
              TargetValue(at(index), dependencies, visit);
            }
          }
        }
      }
    }
  } // namespace

  void TargetUpwards::Judge(
    const LayerGraph& tree,
    Faults& faults
  )
  {
    for (std::size_t index = 0; index < tree.commands.size(); ++index) {
      const auto& command = tree.commands[index];
      std::set<std::string, std::less<>> seen;
      const auto project = TargetProject(tree, command.file);
      const auto use = [&](std::string_view name) {
        const auto prefix = OperandPrefix(name);
        if (prefix.empty() || !seen.emplace(name).second) {
          return;
        }
        const auto report = [&](const auto& owner) {
          if (TargetProject(tree, owner) == project) {
            ReportEdge(
              tree.rows, command, id, name, owner, "it uses target " + std::string(name) + " from " + owner, faults
            );
          }
        };
        if (prefix == name) {
          if (const auto target = tree.targets.find(name); target != tree.targets.end()) {
            auto here = target->second | std::views::filter([&](const auto& file) {
              return TargetProject(tree, file) == project;
            });
            if (
              const auto owner = std::ranges::min_element(
                here,
                {},
                [&](const auto& file) {
              return LayerOf(tree.rows, file);
            }
              );
              owner != std::ranges::end(here)
            ) {
              report(*owner);
            }
          }
        }
        for (std::size_t size = prefix.size(); size != 0; --size) {
          if (
            const auto family = tree.targetPrefixes.find(prefix.substr(0, size)); family != tree.targetPrefixes.end()
          ) {
            std::ranges::for_each(family->second, report);
          }
        }
      };
      TargetOperands(command, [&](const std::string_view written) {
        for (const auto& value : ResolveOperand(tree.operands[index], written)) {
          Items(value, ';', [&](const auto item) {
            TargetValue(item, true, use);
          });
        }
      });
    }
  }
} // namespace architecture_check
