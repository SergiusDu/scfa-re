// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The record that the step before the compiler hands to the step behind it.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
#include "recorded-compile-commands.h"

#include "recorded-compile-commands_generated.h"

#include <cstdint>
#include <stdexcept>

namespace scfa::simulation_includes
{
  namespace
  {
    /** Goes up with each change of the schema that gives a field another meaning. */
    constexpr std::uint32_t kCompileCommandsVersion = 1;
    constexpr std::string_view kSimulationTarget = "scfa_sim";
  } // namespace

  std::string CompileCommandsRecord(
    const std::span<const RecordedCommand> commands
  )
  {
    flatbuffers::FlatBufferBuilder buffer;
    std::vector<flatbuffers::Offset<record::RecordedCompileCommand>> rows;
    rows.reserve(commands.size());
    for (const auto& command : commands) {
      const auto source = buffer.CreateString(command.source);
      const auto output = buffer.CreateString(command.output);
      const auto directory = buffer.CreateSharedString(command.directory); // one for them all
      rows.push_back(record::CreateRecordedCompileCommand(buffer, source, output, directory, command.precompiled));
    }
    const auto target = buffer.CreateString(kSimulationTarget);
    const auto all = buffer.CreateVector(rows);
    record::FinishSizePrefixedRecordedCompileCommandsBuffer(
      buffer, record::CreateRecordedCompileCommands(buffer, kCompileCommandsVersion, target, all)
    );
    return {reinterpret_cast<const char*>(buffer.GetBufferPointer()), buffer.GetSize()};
  }

  std::vector<RecordedCommand> ReadCompileCommandsRecord(
    const std::string_view bytes
  )
  {
    const auto* data = reinterpret_cast<const std::uint8_t*>(bytes.data());
    if (
      bytes.size() < sizeof(flatbuffers::uoffset_t) || bytes.size() >= FLATBUFFERS_MAX_BUFFER_SIZE ||
      flatbuffers::GetPrefixedSize(data) != bytes.size() - sizeof(flatbuffers::uoffset_t)
    ) {
      throw std::runtime_error("the record of the simulation's compile commands is cut or no record");
    }
    flatbuffers::Verifier verifier(data, bytes.size());
    if (!record::VerifySizePrefixedRecordedCompileCommandsBuffer(verifier)) {
      throw std::runtime_error("the record of the simulation's compile commands is broken or of another format");
    }
    const auto& record = *record::GetSizePrefixedRecordedCompileCommands(data);
    if (record.version() != kCompileCommandsVersion) {
      throw std::runtime_error(
        "the record of the simulation's compile commands has the version " + std::to_string(record.version()) +
        ", and this program reads " + std::to_string(kCompileCommandsVersion)
      );
    }
    if (record.target()->string_view() != kSimulationTarget) {
      throw std::runtime_error("the record of compile commands is of another target: " + record.target()->str());
    }
    if (record.commands()->size() == 0) {
      throw std::runtime_error("the record of the simulation's compile commands is empty");
    }
    std::vector<RecordedCommand> commands;
    commands.reserve(record.commands()->size());
    for (const auto* row : *record.commands()) {
      commands.push_back(
        {row->source()->str(), row->output()->str(), row->directory()->str(), row->precompiled_header()}
      );
    }
    return commands;
  }
} // namespace scfa::simulation_includes
