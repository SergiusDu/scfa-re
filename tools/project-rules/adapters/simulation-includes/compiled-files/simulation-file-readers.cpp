// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The record by which the tests see what the check has seen.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
#include "simulation-file-readers.h"

#include "simulation-file-readers_generated.h"

namespace scfa::simulation_includes
{
  std::string SimulationFileReadersRecord(
    const SimulationFileReaders& graph
  )
  {
    constexpr std::uint32_t version = 1;
    flatbuffers::FlatBufferBuilder buffer;
    std::vector<flatbuffers::Offset<record::CompiledSimulationObject>> objects;
    objects.reserve(graph.objects.size());
    for (const auto& object : graph.objects) {
      const auto source = buffer.CreateString(object.source);
      const auto output = buffer.CreateString(object.output);
      objects.push_back(
        record::CreateCompiledSimulationObject(buffer, source, output, object.precompiled, object.includes)
      );
    }
    std::vector<flatbuffers::Offset<record::ReadFile>> files;
    files.reserve(graph.files.size());
    for (const auto& file : graph.files) {
      const auto path = buffer.CreateString(file.path);
      const auto readers = buffer.CreateVector(file.readers);
      files.push_back(record::CreateReadFile(buffer, path, readers));
    }
    const auto allObjects = buffer.CreateVector(objects);
    const auto allFiles = buffer.CreateVector(files);
    record::FinishSizePrefixedSimulationFileReadersBuffer(
      buffer, record::CreateSimulationFileReaders(buffer, version, allObjects, allFiles)
    );
    return {reinterpret_cast<const char*>(buffer.GetBufferPointer()), buffer.GetSize()};
  }
} // namespace scfa::simulation_includes
