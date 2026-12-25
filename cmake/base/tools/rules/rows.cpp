// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads the rows of cmake/settings that the rules ask.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "inside.h"

#include <optional>
#include <utility>

namespace rules
{
  namespace
  {
    template <class Look>
    void ForEachRow(
      const Texts& texts,
      const std::string& file,
      const std::string& name,
      const Look& look
    )
    {
      const auto text = texts.find(file);
      if (text == texts.end()) {
        return;
      }
      for (const Command& command : ReadCMake(file, text->second)) {
        if (command.name == name) {
          look(command);
        }
      }
    }
  } // namespace

  Rows ReadRows(
    const Texts& texts
  )
  {
    Rows rows;
    ForEachRow(texts, kRules, "scfa_rule", [&](const Command& command) {
      Fields fields = FieldsOf(command, {"BORDER", "HOME", "PAGE", "REASON"});
      rows.rules[command.At(0)] = {
        Joined(fields["HOME"]), Joined(fields["PAGE"]), Joined(fields["REASON"]), command.line
      };
    });
    ForEachRow(texts, kMarks, "scfa_marks", [&](const Command& command) {
      Fields fields = FieldsOf(command, {"GIVEN", "ONE_OF", "PLAIN", "STANDS_FOR", "LIES_IN"});
      const std::vector<std::string>& plain = fields["PLAIN"];
      rows.marks[command.At(0)] = {
        fields["GIVEN"], fields["ONE_OF"], {plain.begin(), plain.end()}, fields["STANDS_FOR"], Joined(fields["LIES_IN"])
      };
    });
    ForEachRow(texts, kOwners, "scfa_layer", [&](const Command& command) {
      rows.layers.push_back(command.At(0));
    });
    ForEachRow(texts, kOwners, "scfa_entry", [&](const Command& command) {
      Fields fields = FieldsOf(command, {"LAYER", "KIND", "FOR"});
      rows.entries[command.At(0)] = {Joined(fields["LAYER"]), Joined(fields["KIND"]), command.line};
    });
    ForEachRow(texts, kOwners, "scfa_sources", [&](const Command& command) {
      rows.sources[command.At(0)] = command.line;
    });
    ForEachRow(texts, kOwners, "scfa_owner", [&](const Command& command) {
      std::string line = command.At(0);
      for (std::size_t at = 1; at < command.words.size(); ++at) {
        line += " @" + command.At(at);
      }
      rows.owners.push_back(line);
    });
    ForEachRow(texts, kExceptions, "scfa_exception", [&](const Command& command) {
      Fields fields = FieldsOf(command, {"FILE", "USES", "LAYER", "BECAUSE", "ENDS", "UNTIL"});
      const auto add = [&](std::vector<std::string> files) -> Exception& {
        rows.exceptions.push_back(
          {command.At(0),
           std::move(files),
           {},
           Joined(fields["LAYER"]),
           Joined(fields["BECAUSE"]),
           Joined(fields["ENDS"]),
           Joined(fields["UNTIL"]),
           command.line}
        );
        return rows.exceptions.back();
      };
      if (fields["FILE"].empty()) {
        add({});
        return;
      }
      // One reason can stand for many files: each FILE begins a group with the USES behind it.
      static const std::regex counted("(.*)=([0-9]{1,6})");
      std::string key;
      Exception* row = nullptr;
      for (const Word& word : command.words) {
        if (word.text == "FILE") {
          row = &add({});
          row->line = LineAt(texts.at(kExceptions), word.begin);
        }
        if (fields.contains(word.text)) {
          key = word.text;
        } else if (key == "FILE") {
          row->files.push_back(word.text);
        } else if (key == "USES" && row != nullptr) {
          std::smatch match;
          if (std::regex_match(word.text, match, counted)) {
            row->uses[match[1]] = std::stol(match[2]);
          } else {
            row->uses[word.text] = std::nullopt;
          }
        }
      }
    });
    return rows;
  }
} // namespace rules
