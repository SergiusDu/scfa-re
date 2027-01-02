// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Literal values visible before a CMake command in its own file or function.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
#include "local-operands.h"

#include <optional>
#include <ranges>

namespace architecture_check
{
  namespace
  {
    class LocalOperands
    {
      using Values = std::vector<std::string>;
      using Bindings = OperandBindings;
      enum class Scope
      {
        Choice,
        Function,
        Block
      };
      struct Block
      {
        Bindings outer;
        Scope scope;
        std::optional<Bindings> alternatives;
        bool hasElse = false;
      };

      Bindings values_;
      std::vector<Block> blocks_;
      std::string_view file_;

      void Forget(
        const std::string& name
      )
      {
        values_.erase(name);
        for (auto& block : blocks_ | std::views::reverse) {
          if (block.scope == Scope::Function) {
            return;
          }
          if (block.scope == Scope::Block) {
            block.outer.erase(name);
          }
        }
      }

      void ForgetAll()
      {
        values_.clear();
        for (auto& block : blocks_ | std::views::reverse) {
          if (block.scope == Scope::Function) {
            return;
          }
          if (block.scope == Scope::Block) {
            block.outer.clear();
          }
        }
      }

      static Values ListItems(
        std::string_view rest
      )
      {
        Values items;
        while (!rest.empty()) {
          const auto separator = rest.find(';');
          items.emplace_back(rest.substr(0, separator));
          if (separator == std::string_view::npos) {
            break;
          }
          rest.remove_prefix(separator + 1);
        }
        return items;
      }

      static std::optional<std::string> LiteralList(
        const Command& command,
        const std::size_t first
      )
      {
        std::string result;
        for (std::size_t at = first; at < command.words.size(); ++at) {
          const auto& word = command.words[at].text;
          if (
            word.contains('$') || word.contains('\\') || word.starts_with('[') || word == "CACHE" ||
            word == "PARENT_SCOPE"
          ) {
            return std::nullopt;
          }
          if (at != first) {
            result += ';';
          }
          result += word;
        }
        return result;
      }

      static void MergeBranches(
        Bindings& result,
        const Bindings& branch
      )
      {
        for (auto it = result.begin(); it != result.end();) {
          const auto next = branch.find(it->first);
          if (next == branch.end()) {
            it = result.erase(it); // A path can inherit a value we cannot see.
            continue;
          }
          auto& options = it->second;
          for (const auto& option : next->second) {
            if (!std::ranges::contains(options, option)) {
              options.push_back(option);
            }
          }
          ++it;
        }
      }

    public:
      void InFile(
        const std::string& file
      )
      {
        if (file != file_) {
          values_.clear();
          blocks_.clear();
          file_ = file;
        }
      }

      Bindings At(
        const Command& command
      ) const
      {
        Bindings used;
        if (values_.empty() || command.expanded) {
          return used;
        }
        for (const auto& word : command.words) {
          if (!word.quoted && word.text.starts_with('[')) {
            continue;
          }
          std::string_view text = word.text;
          for (auto at = text.find("${"); at != std::string_view::npos; at = text.find("${", at + 2)) {
            const auto end = text.find('}', at + 2);
            if (end == std::string_view::npos) {
              break;
            }
            if (const auto value = values_.find(text.substr(at + 2, end - at - 2)); value != values_.end()) {
              used.insert(*value);
            }
          }
        }
        return used;
      }

      void After(
        const Command& command
      )
      {
        const auto& kind = command.name;
        const auto name = command.At(0);
        if (command.expanded) {
          ForgetAll();
          return;
        }
        if (
          kind == "if" || kind == "block" || kind == "while" || kind == "foreach" || kind == "function" ||
          kind == "macro"
        ) {
          const bool function = kind == "function" || kind == "macro";
          const auto scope = function ? Scope::Function : kind == "if" ? Scope::Choice : Scope::Block;
          blocks_.push_back({values_, scope, {}});
          if (function || kind == "while" || kind == "foreach") {
            values_.clear();
          }
          if (kind == "foreach") {
            std::size_t first = 1;
            if (command.At(first) == "IN" && command.At(first + 1) == "ITEMS") {
              first += 2;
            }
            if (command.At(first) != "RANGE" && command.At(first) != "IN") {
              if (const auto list = LiteralList(command, first)) {
                values_[name] = ListItems(*list);
              }
            } else if (command.At(first) == "IN" && command.At(first + 1) == "LISTS" && command.words.size() == 4) {
              const auto list = blocks_.back().outer.find(command.At(3));
              if (list != blocks_.back().outer.end() && list->second.size() == 1) {
                values_[name] = ListItems(list->second.front());
              }
            }
          }
        } else if (kind == "else" || kind == "elseif") {
          if (!blocks_.empty()) {
            auto& choice = blocks_.back();
            if (choice.alternatives) {
              MergeBranches(*choice.alternatives, values_);
            } else {
              choice.alternatives = std::move(values_);
            }
            values_ = choice.outer;
            choice.hasElse = kind == "else";
          }
        } else if (
          kind == "endif" || kind == "endblock" || kind == "endwhile" || kind == "endforeach" ||
          kind == "endfunction" || kind == "endmacro"
        ) {
          if (!blocks_.empty()) {
            auto& finished = blocks_.back();
            if (finished.scope == Scope::Choice) {
              if (finished.alternatives) {
                MergeBranches(values_, *finished.alternatives);
              }
              if (!finished.hasElse) {
                MergeBranches(values_, finished.outer);
              }
            } else {
              values_ = std::move(finished.outer);
            }
            blocks_.pop_back();
          }
        } else if (kind == "set" || (kind == "list" && name == "APPEND")) {
          const bool append = kind == "list";
          const auto variable = command.At(append ? 1 : 0);
          const auto prior = values_.find(variable);
          const auto first = append ? 2U : 1U;
          const auto literal = LiteralList(command, first);
          Values assigned;
          if (literal && command.words.size() > first && !variable.empty() && !variable.contains('$')) {
            if (!append) {
              assigned.push_back(*literal);
            } else if (prior == values_.end()) {
              // An inherited list is unknown. Its literal additions are visible.
              assigned.push_back("${" + variable + "};" + *literal);
            } else {
              for (const auto& value : prior->second) {
                assigned.push_back(value.empty() ? *literal : value + ';' + *literal);
              }
            }
          }
          Forget(variable);
          if (!assigned.empty()) {
            values_[variable] = std::move(assigned);
          }
        } else if (kind == "include" || kind == "cmake_language") {
          ForgetAll();
        } else {
          // Output variables and arguments to macros can change values. A bare occurrence can be either.
          for (const auto& word : command.words) {
            if (!word.text.contains('$')) {
              Forget(word.text);
            }
          }
        }
      }
    };
  } // namespace

  std::vector<OperandBindings> ReadLocalOperands(
    const Commands& commands
  )
  {
    LocalOperands reader;
    std::vector<OperandBindings> result;
    result.reserve(commands.size());
    for (const auto& command : commands) {
      reader.InFile(command.file);
      result.push_back(reader.At(command));
      reader.After(command);
    }
    return result;
  }
} // namespace architecture_check
