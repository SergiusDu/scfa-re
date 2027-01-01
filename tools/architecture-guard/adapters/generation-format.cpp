// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Frames and validates the records that make up a generation.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "generation-format.h"
#include "generation-record.h"

#include <cstring>
#include <istream>
#include <limits>
#include <tuple>
#include <type_traits>

namespace architecture_check
{
  namespace
  {
    constexpr std::string_view kVersion = "scfa-architecture-guard-generation-13\n";
    constexpr std::string_view kPassVersion = "scfa-architecture-guard-pass-2\n";

    std::uint64_t Checksum(
      std::string_view bytes
    )
    {
      // The footer detects incomplete or damaged writes. File identities use SHA-256.
      constexpr std::uint64_t prime = 1099511628211ULL;
      std::uint64_t checksum = bytes.size();
      while (bytes.size() >= sizeof(std::uint64_t)) {
        std::uint64_t word = 0;
        std::memcpy(&word, bytes.data(), sizeof(word));
        checksum = (checksum ^ word) * prime;
        bytes.remove_prefix(sizeof(word));
      }
      std::uint64_t tail = 0;
      std::memcpy(&tail, bytes.data(), bytes.size());
      return (checksum ^ tail) * prime;
    }

    struct BadGeneration
    {};

    class Reader
    {
    public:
      static constexpr bool reading = true;
      [[noreturn]] void Invalid() const
      {
        throw BadGeneration{};
      }
      explicit Reader(
        std::string_view bytes
      )
        : bytes_(bytes)
      {}

      std::string_view Take(
        std::size_t size
      )
      {
        if (size > bytes_.size()) {
          throw BadGeneration{};
        }
        const auto result = bytes_.substr(0, size);
        bytes_.remove_prefix(size);
        return result;
      }

      void EnterExpression()
      {
        if (++expressionDepth_ > 512) {
          Invalid();
        }
      }

      void LeaveExpression()
      {
        --expressionDepth_;
      }

      std::size_t Remaining() const
      {
        return bytes_.size();
      }

      template <class T>
      void Number(
        T& value
      )
      {
        const auto bytes = Take(sizeof(value));
        std::memcpy(&value, bytes.data(), sizeof(value));
      }

      void Flag(
        bool& flag
      )
      {
        std::uint8_t value = 0;
        Number(value);
        if (value > 1) {
          throw BadGeneration{};
        }
        flag = value == 1;
      }

      void Size(
        std::size_t& value
      )
      {
        value = 0;
        for (unsigned shift = 0; shift < std::numeric_limits<std::size_t>::digits; shift += 7) {
          std::uint8_t byte = 0;
          Number(byte);
          const auto part = static_cast<std::size_t>(byte & 127);
          if (part > (std::numeric_limits<std::size_t>::max() >> shift)) {
            break;
          }
          value |= part << shift;
          if (byte < 128) {
            return;
          }
        }
        throw BadGeneration{};
      }

      void operator()(
        std::string& value
      )
      {
        std::size_t size = 0;
        Size(size);
        value = Take(size);
      }

      template <class T>
      void operator()(T& value);

    private:
      std::string_view bytes_;
      unsigned expressionDepth_ = 0;
    };

    class Writer
    {
    public:
      static constexpr bool reading = false;
      std::string bytes = std::string(kVersion);

      template <class T>
      void Number(
        const T& value
      )
      {
        bytes.append(reinterpret_cast<const char*>(&value), sizeof(value));
      }

      void Flag(
        bool value
      )
      {
        Number(static_cast<std::uint8_t>(value));
      }

      void operator()(
        const std::string& value
      )
      {
        Size(value.size());
        bytes += value;
      }

      void Size(
        std::size_t value
      )
      {
        while (value >= 128) {
          Number(static_cast<std::uint8_t>((value & 127) | 128));
          value >>= 7;
        }
        Number(static_cast<std::uint8_t>(value));
      }

      template <class T>
      void operator()(const T& value);
    };

    template <class T>
    void Reader::operator()(
      T& value
    )
    {
      Record(*this, value);
    }

    template <class T>
    void Writer::operator()(
      const T& value
    )
    {
      Record(*this, value);
    }

  } // namespace

  std::optional<SavedPass> DecodePass(
    std::istream& input
  )
  {
    std::string magic(kPassVersion.size(), '\0');
    std::uint32_t size = 0;
    if (
      !input.read(magic.data(), magic.size()) || magic != kPassVersion ||
      !input.read(reinterpret_cast<char*>(&size), sizeof(size)) || size > kGenerationLimit ||
      size < sizeof(std::uint64_t)
    ) {
      return std::nullopt;
    }
    std::string bytes(size, '\0');
    if (!input.read(bytes.data(), bytes.size())) {
      return std::nullopt;
    }
    const auto payload = std::string_view(bytes).substr(0, bytes.size() - sizeof(std::uint64_t));
    Reader footer(std::string_view(bytes).substr(payload.size()));
    std::uint64_t checksum = 0;
    footer(checksum);
    if (checksum != Checksum(payload)) {
      return std::nullopt;
    }
    try {
      Reader read(payload);
      SavedPass pass;
      read(pass.program);
      read(pass);
      const auto payloadStart = input.tellg();
      input.seekg(0, std::ios::end);
      const auto bytesLeft = input.tellg() - payloadStart;
      input.seekg(payloadStart);
      if (
        read.Remaining() == 0 && input && bytesLeft >= 0 && static_cast<std::size_t>(bytesLeft) == pass.payloadSize &&
        pass.payloadSize <= kGenerationLimit && (pass.status == 0 || pass.status == 1) && !pass.verdict.empty()
      ) {
        return pass;
      }
    } catch (const BadGeneration&) {}
    return std::nullopt;
  }

  std::string EncodePass(
    const SavedPass& pass,
    const ContentDigest& program
  )
  {
    Writer write;
    write.bytes.clear();
    write(program);
    write(pass);
    write(Checksum(write.bytes));
    if (write.bytes.size() > kGenerationLimit) {
      return {};
    }
    const auto size = static_cast<std::uint32_t>(write.bytes.size());
    std::string result(kPassVersion);
    result.append(reinterpret_cast<const char*>(&size), sizeof(size));
    result += write.bytes;
    return result;
  }

  SavedGeneration DecodeGeneration(
    std::string_view bytes,
    const ContentDigest& program
  )
  {
    if (!bytes.starts_with(kVersion) || bytes.size() < kVersion.size() + sizeof(std::uint64_t)) {
      return {};
    }
    const auto payload = bytes.substr(0, bytes.size() - sizeof(std::uint64_t));
    Reader tail(bytes.substr(payload.size()));
    std::uint64_t checksum = 0;
    tail(checksum);
    if (checksum != Checksum(payload)) {
      return {};
    }
    try {
      Reader read(payload.substr(kVersion.size()));
      ContentDigest installed{};
      read(installed);
      if (installed != program) {
        return {};
      }
      SavedGeneration complete;
      read(complete.rows);
      std::size_t including = 0;
      read.Size(including);
      for (; including != 0; --including) {
        std::string name;
        read(name);
        if (name.empty() || name.contains('\0')) {
          return {};
        }
        const auto [entry, unique] = complete.uses.try_emplace(std::move(name));
        if (!unique) {
          return {};
        }
        read(entry->second);
      }
      while (read.Remaining() != 0) {
        const auto first = payload.size() - read.Remaining();
        std::string name;
        read(name);
        if (name.empty() || name.contains('\0')) {
          return {};
        }
        const auto [entry, unique] = complete.sources.try_emplace(std::move(name));
        if (!unique) {
          return {};
        }
        read(entry->second);
        entry->second.encoded = payload.substr(first, payload.size() - read.Remaining() - first);
      }
      return complete;
    } catch (const BadGeneration&) {
      return {};
    }
  }

  std::string EncodeGeneration(
    const SavedGeneration& generation,
    const ContentDigest& program,
    std::size_t previousSize
  )
  {
    Writer write;
    write.bytes.reserve(previousSize);
    write(program);
    write(generation.rows);
    write.Size(generation.uses.size());
    for (const auto& [name, uses] : generation.uses) {
      write(name);
      write(uses);
    }
    for (const auto& [name, source] : generation.sources) {
      if (source.encoded.empty()) {
        write(name);
        write(source);
      } else {
        write.bytes += source.encoded;
      }
    }
    write(Checksum(write.bytes));
    return std::move(write.bytes);
  }
} // namespace architecture_check
