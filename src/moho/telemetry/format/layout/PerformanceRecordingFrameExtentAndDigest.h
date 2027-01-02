// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Inside the performance recorder only (cmake/ScfaPerformanceRecordingSchema.cmake).
#ifndef SCFA_PERFORMANCE_RECORDER_INSIDE
#error "An inner header of the performance recorder: use moho/telemetry/adapters/session/RecordingSession.h, or add there what you need."
#endif

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include <flatbuffers/base.h>

namespace moho::perfpanel::recording
{
  /**
   * The sizes of one typed frame: bytes 0-3 are the size
   * claim, little-endian, counting the record bytes after the claim; the 8-byte
   * digest stands behind the record. The claim counts the root offset and the
   * 4-byte file identifier among its bytes, so 8 is its smallest value. The
   * largest claim keeps claim plus prefix below `FLATBUFFERS_MAX_BUFFER_SIZE`
   * (2147483647): the generated verifier accepts no buffer of that size or more.
   *
   * This header is the one owner of that extent arithmetic and of the digest
   * bytes: stream ingress and frame admission read the claim through
   * `ClaimedRecordBytesOf` and never re-derive it, and the writer appends the
   * bytes `DigestOfFrameBytes` returns. It includes no schema header, so it
   * stands beside the schema's admission header for callers that only frame
   * bytes.
   */
  inline constexpr std::size_t kSizePrefixBytes = 4;
  inline constexpr std::size_t kDigestBytes = 8;
  inline constexpr std::uint64_t kSmallestClaimedRecordBytes = 8;
  inline constexpr std::uint64_t kLargestClaimedRecordBytes = 2147483642ULL; // 2^31 - 6
  /** The smallest whole frame: its size prefix, the smallest claim and the digest. */
  inline constexpr std::size_t kSmallestFrameBytes =
    kSizePrefixBytes + static_cast<std::size_t>(kSmallestClaimedRecordBytes) + kDigestBytes;

  // Compile-time ties to the pinned library, beside the constants they bind: a
  // library raise that moved any of these bounds turns this header red here, in
  // the same compile, instead of letting the claim arithmetic drift from the
  // verifier that reads the record.
  static_assert(kSizePrefixBytes == sizeof(flatbuffers::uoffset_t));
  static_assert(kSmallestClaimedRecordBytes == sizeof(flatbuffers::uoffset_t) + flatbuffers::kFileIdentifierLength);
  static_assert(
    kLargestClaimedRecordBytes + kSizePrefixBytes < static_cast<std::uint64_t>(FLATBUFFERS_MAX_BUFFER_SIZE)
  );
  static_assert(kDigestBytes == sizeof(std::uint64_t));

  /**
   * @brief The record size a frame's size prefix claims.
   *
   * @param sizePrefix at least `kSizePrefixBytes` bytes; only the first four
   * are looked at, little-endian.
   * @return the claimed record bytes; the size prefix itself and the digest
   * behind the record are not counted.
   * @pre `sizePrefix.size()` is at least `kSizePrefixBytes`. Admission guards
   * this with `kSmallestFrameBytes`; stream ingress guards it with the count
   * of bytes actually delivered. No bound is judged here: a claim outside
   * `kSmallestClaimedRecordBytes` to `kLargestClaimedRecordBytes` is answered
   * by the caller that owns that row.
   */
  [[nodiscard]] inline std::uint64_t ClaimedRecordBytesOf(
    const std::span<const std::uint8_t> sizePrefix
  ) noexcept
  {
    return static_cast<std::uint64_t>(sizePrefix[0]) | (static_cast<std::uint64_t>(sizePrefix[1]) << 8u) |
      (static_cast<std::uint64_t>(sizePrefix[2]) << 16u) | (static_cast<std::uint64_t>(sizePrefix[3]) << 24u);
  }

  /**
   * @brief The digest bytes standing behind one frame's prefix and record.
   *
   * FNV-1a over exactly the bytes given, stored little-endian: the bytes the
   * writer appends behind the record and the reader compares against the
   * trailer. It finds accidental damage only; it proves nothing about who
   * wrote the frame.
   *
   * @param bytesBeforeDigest the size prefix and record, digest excluded.
   * @return the stored digest bytes.
   */
  [[nodiscard]] inline std::array<std::uint8_t, kDigestBytes> DigestOfFrameBytes(
    const std::span<const std::uint8_t> bytesBeforeDigest
  ) noexcept
  {
    std::uint64_t digest = 0xcbf29ce484222325ULL;
    for (const std::uint8_t byte : bytesBeforeDigest) {
      digest = (digest ^ byte) * 0x100000001b3ULL;
    }
    std::array<std::uint8_t, kDigestBytes> stored{};
    for (std::size_t byte = 0; byte < kDigestBytes; ++byte) {
      stored[byte] = static_cast<std::uint8_t>((digest >> (8u * byte)) & 0xffu);
    }
    return stored;
  }
} // namespace moho::perfpanel::recording
