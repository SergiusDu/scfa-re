// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "core/JsonFields.h"

#include <stdexcept>
#include <string>

namespace scfa::performance
{
  const JsonNode& Require(
    const JsonNode* value,
    const Kind kind,
    const std::string_view error
  )
  {
    if (value == nullptr || value->kind != kind) {
      throw std::runtime_error(std::string(error));
    }
    return *value;
  }

  std::uint64_t Unsigned(
    const JsonNode& value,
    const std::string_view label
  )
  {
    if ((value.kind == Kind::Number || value.kind == Kind::String) && value.text.size() <= 20) {
      if (const auto exact = ParseInteger<std::uint64_t>(value.text)) {
        return *exact;
      }
    }
    throw std::runtime_error(std::string(label) + " must be an unsigned 64-bit integer");
  }

  std::optional<std::uint64_t> OptionalUnsigned(
    const JsonNode* value,
    const std::string_view label
  )
  {
    if (value == nullptr || value->kind == Kind::Null) {
      return std::nullopt;
    }
    return Unsigned(*value, label);
  }

  std::optional<std::int64_t> Tick(
    const JsonNode* value,
    const std::string_view label
  )
  {
    if (value == nullptr || value->kind == Kind::Null) {
      return std::nullopt;
    }
    if (value->kind == Kind::Number) {
      if (const auto tick = ParseInteger<std::int64_t>(value->text)) {
        return tick;
      }
    }
    throw std::runtime_error(std::string(label) + " must be an integer or null");
  }

  std::uint64_t EventId(
    const JsonNode& receipt
  )
  {
    static_cast<void>(Require(&receipt, Kind::Object, "input receipt must be an object"));
    if (const auto* value = receipt.Get("id")) {
      return Unsigned(*value, "input event ID");
    }
    throw std::runtime_error("input event ID must be an unsigned 64-bit integer");
  }

  JsonNode Integer(
    const std::uint64_t value
  )
  {
    return online::JsonDigits(std::to_string(value));
  }
} // namespace scfa::performance
