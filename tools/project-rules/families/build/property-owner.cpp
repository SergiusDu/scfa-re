// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Ownership of literal global properties and their visible name families.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "property-owner.h"

#include "build-input.h"

namespace architecture_check
{
  namespace
  {
    const Word* GlobalProperty(
      const Command& command,
      const bool writes
    )
    {
      if (command.name == "get_cmake_property") {
        return command.words.size() > 1 ? &command.words[1] : nullptr;
      }
      const std::size_t scope = writes ? 0 : 1;
      if ((writes || command.name == "get_property") && command.At(scope) == "GLOBAL") {
        for (std::size_t at = scope + 1; at + 1 < command.words.size(); ++at) {
          if (command.At(at) == "PROPERTY") {
            return &command.words[at + 1];
          }
        }
      }
      return nullptr;
    }
  } // namespace

  void GlobalOwner::Judge(
    const LayerGraph& tree,
    Faults& faults
  )
  {
    struct Access
    {
      const Command& command;
      std::string name;
      bool writes;
    };
    std::vector<Access> accesses;
    Definitions exact;
    Definitions prefixes;
    for (std::size_t index = 0; index < tree.commands.size(); ++index) {
      const auto& command = tree.commands[index];
      const bool writes = command.name == "set_property" || command.name == "define_property";
      const auto* operand = GlobalProperty(command, writes);
      if (operand == nullptr) {
        continue;
      }
      const auto& written = operand->text;
      if (OperandPrefix(written).empty()) {
        faults.push_back(
          {std::string(id),
           command.file,
           command.line,
           command.function + '|' + command.name + '|' + written,
           "global property operand has no literal name or prefix: " + written,
           "Give the property a literal prefix owned by its writer"}
        );
        continue;
      }
      for (auto name : ResolveOperand(tree.operands[index], written)) {
        if (writes) {
          const auto prefix = OperandPrefix(name);
          auto& owners = prefix == name ? exact : prefixes;
          owners[std::string(prefix)].insert(command.file);
        }
        accesses.push_back({command, std::move(name), writes});
      }
    }
    for (const auto& [command, name, writes] : accesses) {
      const auto prefix = OperandPrefix(name);
      const auto layer = LayerOf(tree.rows, command.file);
      std::set<std::string_view> reported;
      const auto report = [&](const auto& owners, const bool family, const bool sameName) {
        for (const auto& file : owners) {
          if (file == command.file || (writes && sameName && file > command.file) || !reported.insert(file).second) {
            continue;
          }
          if (writes) {
            faults.push_back(
              {std::string(id),
               command.file,
               command.line,
               name,
               "global property " + name + " is also written by " + file,
               "Give the property one writer, or give the two meanings distinct names"}
            );
          } else if (family && LayerOf(tree.rows, file) >= 0 && layer > LayerOf(tree.rows, file)) {
            faults.push_back(
              {std::string(id),
               command.file,
               command.line,
               name,
               "global property " + name + " belongs to " + file + " in another layer",
               "Read the property through the interface of its owner"}
            );
          } else {
            ReportEdge(
              tree.rows, command, id, name, file, "it reads global property " + name + " from " + file, faults
            );
          }
        }
      };
      if (prefix == name) {
        if (const auto owner = exact.find(name); owner != exact.end()) {
          report(owner->second, false, true);
        }
      }
      for (std::size_t size = prefix.size(); size != 0; --size) {
        if (const auto family = prefixes.find(prefix.substr(0, size)); family != prefixes.end()) {
          report(family->second, true, prefix != name && size == prefix.size());
        }
      }
    }
  }
} // namespace architecture_check
