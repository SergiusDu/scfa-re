// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <optional>
#include <span>
#include <vector>

namespace scfa::performance
{
  /**
   * The most already-supplied bytes of one frame: the dispatcher obtained the
   * first min(8, n) bytes of the input to decide the family once, and hands at
   * most those 8 bytes of a frame on here.
   */
  inline constexpr std::size_t kLargestInitialTypedFrameBytes = 8;

  /**
   * How reading one typed frame ended. No digest, identifier, structure or
   * meaning is judged here; a complete frame goes to that later layer whole.
   */
  enum class TypedFrameOutcome
  {
    /** The whole frame was received: prefix, record and digest. */
    Complete,
    /** The input ended at the frame boundary; not one byte of a frame was there. */
    NoFrame,
    /** The input ended inside the frame: inside the size prefix, the record or the digest. */
    CutFrame,
    /**
     * The size claim stands outside the bounds in
     * `PerformanceRecordingFrameExtentAndDigest.h` (`kSmallestClaimedRecordBytes` to
     * `kLargestClaimedRecordBytes`).
     */
    InvalidSize,
    /**
     * Reading failed, the memory for bytes that were there ran out, the
     * supplied span was longer than kLargestInitialTypedFrameBytes, or
     * frameOffset plus the bytes received cannot be represented. A clean end
     * of input is never this outcome: it is `NoFrame` or `CutFrame` by
     * position.
     */
    ReaderFailed,
  };

  /**
   * The result of reading one typed frame. Move-only: the copy operations are
   * deleted, so handing the result on transfers the frame storage and can
   * never copy a whole frame.
   */
  struct TypedFrameRead
  {
    TypedFrameRead() = default;
    TypedFrameRead(const TypedFrameRead&) = delete;
    TypedFrameRead& operator=(const TypedFrameRead&) = delete;
    TypedFrameRead(TypedFrameRead&&) = default;
    TypedFrameRead& operator=(TypedFrameRead&&) = default;

    TypedFrameOutcome outcome = TypedFrameOutcome::NoFrame;
    /**
     * The complete frame, prefix and digest included; empty unless `outcome`
     * is `Complete`. On `Complete` the reader's local storage is moved here.
     */
    std::vector<std::uint8_t> frame;
    /**
     * Bytes of this frame that were actually observed, the already-supplied
     * ones included. Each read's count is added before its outcome is
     * classified, so bytes a failing read delivered are counted too.
     */
    std::uint64_t bytesReceived = 0;
    /**
     * `frameOffset` plus `bytesReceived`: where the next frame would start.
     * When that sum cannot be represented the outcome is `ReaderFailed`, this
     * holds the largest uint64_t value and no offset is to be sought from it.
     */
    std::uint64_t nextOffset = 0;
    /**
     * Claim plus prefix and digest; set once the first 4 bytes were received,
     * the already-supplied ones included, even when storing them failed, a
     * failing read delivered them, the claim is then refused, or a later step
     * fails.
     */
    std::optional<std::uint64_t> claimedFrameBytes;
    /**
     * On `ReaderFailed`: true when the memory for bytes that were there ran
     * out, false when reading itself failed, the supplied span was too long, or
     * the next offset could not be represented.
     */
    bool allocationFailed = false;
  };

  /** Read one frame incrementally. The prefix is already read from input. Allocate only as bytes arrive. */
  [[nodiscard]] TypedFrameRead
  ReadTypedFrame(std::istream& input, std::span<const std::uint8_t> initialBytes, std::uint64_t frameOffset);
} // namespace scfa::performance
