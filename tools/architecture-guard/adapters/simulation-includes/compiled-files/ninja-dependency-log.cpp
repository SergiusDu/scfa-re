// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads the log in which Ninja keeps what the compiler said that it read for each object.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
#include "ninja-dependency-log.h"

#include <string>
#include <unordered_set>

namespace scfa::simulation_includes
{
  namespace
  {
    // https://github.com/ninja-build/ninja/blob/v1.13.2/src/deps_log.cc
    constexpr std::string_view kSignature = "# ninjadeps\n";
    constexpr std::uint32_t kDependencyRecord = std::uint32_t{1} << 31;
    constexpr std::size_t kMaxRecordSize = (std::size_t{1} << 19) - 1;
    constexpr std::size_t kDependencyHeader = 3 * kNinjaWordSize;

    [[noreturn]] void RejectRecord(
      const std::string_view reason,
      const std::size_t start
    )
    {
      throw std::runtime_error(std::string(reason) + " at byte " + std::to_string(start));
    }
  } // namespace

  std::uint32_t ReadNinjaWord(
    const std::string_view bytes,
    const std::size_t offset
  ) noexcept
  {
    std::uint32_t value = 0;
    for (std::uint32_t index = 0; index < kNinjaWordSize; ++index) {
      const auto byte = static_cast<std::uint8_t>(bytes[offset + index]);
      value |= std::uint32_t{byte} << (index * 8);
    }
    return value;
  }

  std::vector<NinjaNode> ReadNinjaLog(
    const std::string_view bytes
  )
  {
    const auto headerSize = kSignature.size() + kNinjaWordSize;
    if (bytes.size() < headerSize || !bytes.starts_with(kSignature)) {
      throw std::runtime_error("missing Ninja dependency log signature");
    }
    if (ReadNinjaWord(bytes, kSignature.size()) != kNinjaDepsVersion) {
      throw std::runtime_error("unsupported Ninja dependency log version");
    }

    std::vector<NinjaNode> nodes;
    std::unordered_set<std::string_view> names;
    for (auto offset = headerSize; offset < bytes.size();) {
      if (bytes.size() - offset < kNinjaWordSize) {
        throw IncompleteNinjaLog("incomplete Ninja record header at byte " + std::to_string(offset));
      }
      const auto tag = ReadNinjaWord(bytes, offset);
      const auto start = offset + kNinjaWordSize;
      const auto size = tag & (kDependencyRecord - 1);
      if (size % kNinjaWordSize != 0 || size < 2 * kNinjaWordSize || size > kMaxRecordSize) {
        RejectRecord("invalid Ninja record size", start);
      }
      if (size > bytes.size() - start) {
        throw IncompleteNinjaLog("incomplete Ninja record at byte " + std::to_string(start));
      }
      offset = start + size;

      if ((tag & kDependencyRecord) != 0) {
        if (size < kDependencyHeader) {
          RejectRecord("incomplete Ninja dependency record", start);
        }
        const auto output = ReadNinjaWord(bytes, start);
        if (output >= nodes.size()) {
          RejectRecord("unknown Ninja output ID", start);
        }
        const auto inputs = bytes.substr(start + kDependencyHeader, size - kDependencyHeader);
        for (std::size_t index = 0; index < inputs.size(); index += kNinjaWordSize) {
          if (ReadNinjaWord(inputs, index) >= nodes.size()) {
            RejectRecord("unknown Ninja dependency ID", start + kDependencyHeader + index);
          }
        }
        const auto low = ReadNinjaWord(bytes, start + kNinjaWordSize);
        const auto high = ReadNinjaWord(bytes, start + 2 * kNinjaWordSize);
        nodes[output].mtime = std::uint64_t{low} | (std::uint64_t{high} << 32);
        nodes[output].dependencyIds = inputs;
        nodes[output].hasDependencies = true;
        continue;
      }

      const auto ordinal = ReadNinjaWord(bytes, offset - kNinjaWordSize);
      auto name = bytes.substr(start, size - kNinjaWordSize);
      while (!name.empty() && name.back() == '\0') {
        name.remove_suffix(1);
      }
      if (
        ordinal != ~static_cast<std::uint32_t>(nodes.size()) || name.empty() ||
        name.find('\0') != std::string_view::npos || !names.insert(name).second
      ) {
        RejectRecord("invalid or duplicate Ninja path record", start);
      }
      nodes.push_back({.path = name});
    }
    return nodes;
  }
} // namespace scfa::simulation_includes
