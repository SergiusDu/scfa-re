// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <charconv>
#include <cstdint>
#include <optional>
#include <string_view>

#include "online/Json.h"

namespace scfa::performance
{
  using online::JsonNode;
  using Kind = JsonNode::Kind;

  template <class Integer>
  [[nodiscard]] std::optional<Integer> ParseInteger(
    const std::string_view text
  )
  {
    Integer number{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);
    if (error != std::errc{} || end != text.data() + text.size()) {
      return std::nullopt;
    }
    return number;
  }

  [[nodiscard]] JsonNode ReadRecord(const std::string& line);
  [[nodiscard]] const JsonNode& Require(const JsonNode* value, Kind kind, std::string_view error);
  [[nodiscard]] std::uint64_t Unsigned(const JsonNode& value, std::string_view label);
  [[nodiscard]] std::optional<std::uint64_t> OptionalUnsigned(const JsonNode* value, std::string_view label);
  [[nodiscard]] std::optional<std::int64_t> Tick(const JsonNode* value, std::string_view label);
  [[nodiscard]] std::uint64_t EventId(const JsonNode& receipt);
  [[nodiscard]] JsonNode Integer(std::uint64_t value);
} // namespace scfa::performance
