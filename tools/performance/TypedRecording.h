// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <iosfwd>
#include <span>

#include "JsonFields.h"

namespace scfa::performance
{
  class TypedRecording
  {
  public:
    /** The supplied bytes have already been read from the start of input. */
    TypedRecording(std::istream& input, std::span<const std::uint8_t> prefix);

    /** Return a null node at EOF. A truncated final frame sets partialTail. */
    [[nodiscard]] JsonNode Read(bool& partialTail);

  private:
    std::istream& mInput;
    std::span<const std::uint8_t> mPrefix;
    std::uint64_t mOffset = 0;
  };
} // namespace scfa::performance
