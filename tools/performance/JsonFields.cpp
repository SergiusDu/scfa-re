// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "JsonFields.h"

#include <cmath>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace scfa::performance
{
  namespace
  {
    void RequireUtf8(
      const std::string_view text
    )
    {
      std::string_view::size_type at = 0;
      while (at < text.size()) {
        const auto lead = static_cast<unsigned char>(text[at++]);
        if (lead < 0x80) {
          continue;
        }
        if (lead < 0xC2 || lead > 0xF4) {
          throw std::runtime_error("invalid UTF-8");
        }
        const auto tails = lead < 0xE0 ? 1U : lead < 0xF0 ? 2U : 3U;
        if (text.size() - at < tails) {
          throw std::runtime_error("incomplete UTF-8");
        }
        const auto firstTail = static_cast<unsigned char>(text[at]);
        if (
          (lead == 0xE0 && firstTail < 0xA0) || (lead == 0xED && firstTail >= 0xA0) ||
          (lead == 0xF0 && firstTail < 0x90) || (lead == 0xF4 && firstTail >= 0x90)
        ) {
          throw std::runtime_error("invalid UTF-8");
        }
        for (unsigned i = 0; i < tails; ++i) {
          if ((static_cast<unsigned char>(text[at++]) & 0xC0) != 0x80) {
            throw std::runtime_error("invalid UTF-8 continuation");
          }
        }
      }
    }

    void RequireJsonStrings(
      const std::string_view text
    )
    {
      bool inside = false;
      for (std::size_t at = 0; at < text.size(); ++at) {
        const char c = text[at];
        if (c == '"') {
          inside = !inside;
        } else if (inside && c == '\\') {
          ++at;
          if (at == text.size() || std::string_view(R"("\/bfnrtu)").find(text[at]) == std::string_view::npos) {
            throw std::runtime_error("invalid JSON string escape");
          }
        } else if (inside && static_cast<unsigned char>(c) < 0x20) {
          throw std::runtime_error("unescaped control character in JSON string");
        }
      }
    }

    void ValidateValues(
      const JsonNode& value
    )
    {
      if (
        value.kind == Kind::Number && !std::isfinite(value.number) &&
        value.text.find_first_of(".eE") != std::string::npos
      ) {
        throw std::runtime_error("JSON number is outside the recording codec's finite range");
      }
      if (value.kind == Kind::Object) {
        std::unordered_set<std::string_view> names;
        names.reserve(value.members.size());
        for (const auto& [key, child] : value.members) {
          if (!names.insert(key).second) {
            throw std::runtime_error("duplicate JSON field " + key);
          }
          ValidateValues(child);
        }
      }
      if (value.kind == Kind::Array) {
        for (const auto& child : value.items) {
          ValidateValues(child);
        }
      }
    }
  } // namespace

  JsonNode ReadRecord(
    const std::string& line
  )
  {
    RequireUtf8(line);
    RequireJsonStrings(line);
    auto record = online::ParseJson(line);
    if (!record) {
      throw std::runtime_error(record.error());
    }
    static_cast<void>(Require(&*record, Kind::Object, "record must be a JSON object"));
    ValidateValues(*record);
    return std::move(*record);
  }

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
