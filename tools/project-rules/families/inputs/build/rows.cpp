// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads the rows of cmake/settings that the rules ask.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "../../build/facts.h"
#include "../names/read-naming-settings.h"

#include <charconv>
#include <optional>
#include <utility>

namespace architecture_check
{
  namespace
  {
    std::optional<std::string> BracketText(
      const std::string& word
    )
    {
      const auto delimiter = word.find('[', 1);
      if (word.starts_with('[') && delimiter != std::string::npos && word.size() >= 2 * (delimiter + 1)) {
        return word.substr(delimiter + 1, word.size() - 2 * (delimiter + 1));
      }
      return std::nullopt;
    }

    template <class Look>
    void ForEachRow(
      const BuildInput& input,
      const std::string& file,
      const std::string& name,
      const Look& look
    )
    {
      if (!input.commands.contains(file)) {
        return;
      }
      for (const Command& command : CommandsIn(input, file)) {
        if (command.name == name) {
          look(command);
        }
      }
    }
  } // namespace

  Rows ReadRows(
    const BuildInput& input
  )
  {
    Rows rows;
    ForEachRow(input, kRules, "scfa_rule", [&](const Command& command) {
      RowFields fields = FieldsOf(command, {"BORDER", "HOME", "PAGE", "REASON"});
      rows.rules[command.At(0)] = {
        Joined(fields["HOME"]), Joined(fields["PAGE"]), Joined(fields["REASON"]), command.line, Joined(fields["BORDER"])
      };
    });
    ForEachRow(input, kMarks, "scfa_marks", [&](const Command& command) {
      RowFields fields = FieldsOf(command, {"GIVEN", "ONE_OF", "PLAIN", "STANDS_FOR", "LIES_IN"});
      const std::vector<std::string>& plain = fields["PLAIN"];
      rows.marks[command.At(0)] = {
        fields["GIVEN"], fields["ONE_OF"], {plain.begin(), plain.end()}, fields["STANDS_FOR"], Joined(fields["LIES_IN"])
      };
    });
    ForEachRow(input, kOwners, "scfa_layer", [&](const Command& command) {
      rows.layers.push_back(command.At(0));
    });
    ForEachRow(input, kOwners, "scfa_entry", [&](const Command& command) {
      RowFields fields = FieldsOf(command, {"LAYER", "KIND", "FOR"});
      rows.entries[command.At(0)] = {Joined(fields["LAYER"]), Joined(fields["KIND"]), command.line};
    });
    ForEachRow(input, kOwners, "scfa_dispatch", [&](const Command& command) {
      auto fields = FieldsOf(command, {"CALLS", "EVAL", "BECAUSE"});
      auto& row = rows.dispatch[command.At(0)];
      row.calls = std::move(fields["CALLS"]);
      for (const auto& word : fields["EVAL"]) {
        if (auto text = BracketText(word)) {
          row.eval.push_back(std::move(*text));
        }
      }
    });
    ForEachRow(input, kOwners, "scfa_sources", [&](const Command& command) {
      rows.sources[command.At(0)] = command.line;
    });
    ForEachRow(input, kOwners, "scfa_owner", [&](const Command& command) {
      std::string line = command.At(0);
      for (std::size_t at = 1; at < command.words.size(); ++at) {
        line += " @" + command.At(at);
      }
      rows.owners.push_back(line);
    });
    const auto readException = [&](const Command& command) {
      RowFields fields = FieldsOf(command, {"FILE", "USES", "LAYER", "BECAUSE", "ENDS", "UNTIL", "COUNT"});
      const auto add = [&](std::vector<std::string> files) -> BuildException& {
        rows.exceptions.push_back(
          {{command.At(0),
            std::move(files),
            {},
            Joined(fields["BECAUSE"]),
            Joined(fields["ENDS"]),
            Joined(fields["UNTIL"]),
            command.line},
           Joined(fields["LAYER"])}
        );
        auto& row = rows.exceptions.back();
        if (command.file != kExceptions) {
          row.origin = command.file;
        }
        return row;
      };
      if (fields["FILE"].empty()) {
        auto& row = add({});
        const std::string countText = Joined(fields["COUNT"]);
        long count = 0;
        const auto parsed = std::from_chars(countText.data(), countText.data() + countText.size(), count);
        if (parsed.ec == std::errc{} && parsed.ptr == countText.data() + countText.size() && count > 0) {
          row.limit = count;
        }
        return;
      }
      // One reason can stand for many files: each FILE begins a group with the USES behind it.
      std::string key;
      BuildException* row = nullptr;
      for (const Word& word : command.words) {
        if (word.text == "FILE") {
          row = &add({});
          row->line = LineAt(input.texts.at(command.file), word.begin);
        }
        if (fields.contains(word.text)) {
          key = word.text;
        } else if (key == "FILE") {
          row->files.push_back(word.text);
        } else if (key == "USES" && row != nullptr) {
          const auto equals = word.text.rfind('=');
          const std::string_view value = std::string_view(word.text).substr(equals + 1);
          if (
            equals != std::string::npos && !value.empty() && value.size() <= 6 &&
            std::ranges::all_of(value, AsciiDigit) && !word.text.contains('\n')
          ) {
            long count = 0;
            std::from_chars(value.data(), value.data() + value.size(), count);
            row->uses[word.text.substr(0, equals)] = count;
          } else {
            row->uses[word.text] = std::nullopt;
          }
        }
      }
    };
    ForEachRow(input, kExceptions, "scfa_exception", readException);
    ForEachRow(input, kNamingDebt, "scfa_exception", readException);
    return rows;
  }
  Rows ReadRows(
    const Texts& texts
  )
  {
    Tree settings;
    for (const auto file : {kRules, kMarks, kOwners, kExceptions, kNamingDebt}) {
      if (const auto found = texts.find(file); found != texts.end()) {
        settings.texts.insert(*found);
      }
    }
    return ReadRows(BuildInput(settings));
  }
} // namespace architecture_check
