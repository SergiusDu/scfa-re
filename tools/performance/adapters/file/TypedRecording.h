// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <cstdio>
#include <span>

#include "core/JsonFields.h"

namespace scfa::performance
{
  /**
   * Why one typed frame was refused, by the row of contract 30ca2d section 8.3
   * that decides it. `None` stands on every record that was read; the caller
   * resets it before each record and reads it only on a refusal this class
   * threw, so a refusal from a later layer keeps `None`.
   */
  enum class TypedRefusal
  {
    None,
    /** The size claim, the digest or the structure was refused (rows 8, 10, 12). */
    Damaged,
    /** The reading failed, or no memory for bytes that were there (row 2). */
    ReaderFailed,
    /** The frame was whole and rightly digested, but its meaning was refused (row 13). */
    Contradictory,
    /** The digest was right and the file identifier is another schema's (row 11). */
    NotSupported,
  };

  class TypedRecording
  {
  public:
    /** The supplied bytes have already been read from the start of input. */
    TypedRecording(std::FILE* input, std::span<const std::uint8_t> prefix);

    /**
     * Return a null node at EOF. A truncated final frame sets partialTail.
     * On a refusal the error text is thrown and `refusal` names its row; the
     * identifier is compared only after the digest of a whole frame matched,
     * so a cut or wrongly digested foreign frame is never `NotSupported`.
     */
    [[nodiscard]] JsonNode Read(bool& partialTail, TypedRefusal& refusal);

  private:
    std::FILE* mInput;
    std::span<const std::uint8_t> mPrefix;
    std::uint64_t mOffset = 0;
  };
} // namespace scfa::performance
