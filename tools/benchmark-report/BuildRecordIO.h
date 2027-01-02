// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#what-comes-back
#pragma once

#include <flatbuffers/flatbuffers.h>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace benchmark_report
{
  template <typename Table>
  std::vector<std::uint8_t> ReadVerifiedBuildRecord(
    std::istream& input,
    const char* identifier
  )
  {
    std::uint8_t prefix[sizeof(flatbuffers::uoffset_t)];
    if (!input.read(reinterpret_cast<char*>(prefix), sizeof(prefix))) {
      return {};
    }
    const auto size = flatbuffers::GetPrefixedSize(prefix);
    if (size >= FLATBUFFERS_MAX_BUFFER_SIZE - sizeof(prefix)) {
      return {};
    }
    const auto body = input.tellg();
    input.seekg(0, std::ios::end);
    if (!input || input.tellg() - body != size || !input.seekg(body)) {
      return {};
    }
    std::vector<std::uint8_t> bytes(sizeof(prefix) + size);
    std::ranges::copy(prefix, bytes.begin());
    if (!input.read(reinterpret_cast<char*>(bytes.data() + sizeof(prefix)), size)) {
      return {};
    }
    flatbuffers::Verifier verifier(bytes.data(), bytes.size());
    if (!verifier.VerifySizePrefixedBuffer<Table>(identifier)) {
      return {};
    }
    return bytes;
  }

  inline void PublishBuildRecord(
    const std::filesystem::path& path,
    const flatbuffers::FlatBufferBuilder& buffer
  )
  {
    auto temporary = path;
    temporary += ".pending";
    std::ofstream output(temporary, std::ios::binary);
    output.write(reinterpret_cast<const char*>(buffer.GetBufferPointer()), std::streamsize(buffer.GetSize()));
    output.close();
    if (!output) {
      throw std::runtime_error("cannot write the build benchmark record " + path.string());
    }
    std::filesystem::rename(temporary, path);
  }
} // namespace benchmark_report
