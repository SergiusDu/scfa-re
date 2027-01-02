// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads Ninja's list of compile commands with the parser of FlatBuffers, without a schema: with one, that parser takes
// a row as a bare list of values, and a name twice when one of the two is null.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#ninjas-list-of-commands
#include "read-ninja-compile-commands.h"

#include <flatbuffers/idl.h>

#include <array>
#include <stdexcept>

namespace scfa::simulation_includes
{
  namespace
  {
    /** The names of a row, in the order in which FlexBuffers keeps them: by the alphabet. */
    constexpr std::array<std::string_view, 4> kNames{"command", "directory", "file", "output"};

    NinjaCompileCommand ReadRow(
      const flexbuffers::Reference row,
      const std::string& place
    )
    {
      std::array<std::string_view, kNames.size()> texts;
      bool whole = row.IsMap() && row.AsMap().size() == kNames.size();
      for (std::size_t index = 0; whole && index < kNames.size(); ++index) {
        const auto fields = row.AsMap();
        const auto value = fields.Values()[index];
        whole = fields.Keys()[index].AsKey() == kNames[index] && value.IsString();
        if (whole) {
          const auto text = value.AsString();
          texts[index] = {text.c_str(), text.length()};
        }
      }
      if (!whole) {
        throw std::runtime_error(place + " has not exactly the texts command, directory, file and output");
      }
      for (std::size_t index = 0; index < kNames.size(); ++index) {
        if (texts[index].contains('\0')) {
          throw std::runtime_error(place + " has a zero byte in its " + std::string(kNames[index]));
        }
      }
      return {.command = texts[0], .directory = texts[1], .file = texts[2], .output = texts[3]};
    }
  } // namespace

  NinjaCompileCommands::NinjaCompileCommands(
    const std::string& name,
    const std::string& text
  )
  {
    flatbuffers::IDLOptions options;
    options.strict_json = true;
    flatbuffers::Parser parser(options);
    if (!parser.ParseFlexBuffer(text.c_str(), nullptr, &texts_)) {
      throw std::runtime_error(name + " cannot be read as JSON: " + parser.error_);
    }
    // The parser ends with the first value and does not look at what follows.
    const auto behind = std::string_view(text).substr(static_cast<std::size_t>(parser.BytesConsumed()));
    if (behind.find_first_not_of(" \t\r\n") != std::string_view::npos) {
      throw std::runtime_error(name + " goes on behind its JSON value");
    }
    const auto root = flexbuffers::GetRoot(texts_.GetBuffer());
    if (!root.IsUntypedVector()) {
      throw std::runtime_error(name + " must be a JSON array");
    }
    const auto list = root.AsVector();
    rows_.reserve(list.size());
    for (std::size_t index = 0; index < list.size(); ++index) {
      rows_.push_back(ReadRow(list[index], name + ": row " + std::to_string(index + 1)));
    }
  }

  std::span<const NinjaCompileCommand> NinjaCompileCommands::Rows() const
  {
    return rows_;
  }
} // namespace scfa::simulation_includes
