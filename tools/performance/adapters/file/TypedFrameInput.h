// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <span>
#include <vector>

namespace scfa::performance
{
  /**
   * Frame extent -- the size prefix, the claim bounds and the digest behind
   * the record (contract 30ca2d section 7.4) -- is owned by
   * `src/moho/telemetry/format/layout/PerformanceRecordingFrameExtentAndDigest.h`, and
   * the native read behind this reader -- one borrowed binary `std::FILE`,
   * one `fread` per request, clean end told from failed reading -- is owned
   * by `TypedFileRead.h` beside this file; this reader holds no bound,
   * decoder or `fread` classification of its own.
   */

  /**
   * The most already-supplied bytes of one frame (contract 30ca2d section 8.1):
   * the dispatcher obtained the first min(8, n) bytes of the input to decide
   * the family once, and hands at most those 8 bytes of a frame on here.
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
    /** The size claim stands outside the bounds of section 7.4. */
    InvalidSize,
    /**
     * Reading failed (a null handle counts here when a read was needed),
     * the memory for bytes that were there ran out, the supplied span was
     * longer than kLargestInitialTypedFrameBytes, or frameOffset plus the
     * bytes received cannot be represented. A clean end of input is never
     * this outcome: it is `NoFrame` or `CutFrame` by position.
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
     * out, false when reading itself failed, a read was needed through a
     * null handle, the supplied span was too long, or the next offset could
     * not be represented.
     */
    bool allocationFailed = false;
  };

  /**
   * Read one typed frame from the borrowed binary file `file`, whose
   * position stands right after `initialBytes`: the bytes a caller already
   * took from the start of this frame, for instance the family prefix, are
   * given here instead of being sought back. This function opens, closes
   * and seeks nothing; the caller owns `file` and uses it from this one
   * reader at a time.
   *
   * @pre `initialBytes.size()` is at most kLargestInitialTypedFrameBytes (8):
   * the dispatcher obtained the first min(8, n) bytes of the input (contract
   * 30ca2d section 8.1). A longer span is refused with `ReaderFailed` before
   * any byte is read or stored and counted in full in `bytesReceived`; no
   * supplied byte is ever silently discarded and `Complete` is never returned
   * for such a span, so nothing past a frame's end can be lost unnoticed here.
   * @pre `file` is a live `std::FILE` open for binary reading by the one
   * opening owner, `platform::OpenFile` or `platform::OpenSharedFile` in
   * `src/platform/OpenFile.h`, or null (next paragraph). Text mode is
   * outside this contract: translation would make the delivered byte count
   * differ from the bytes on disk. A closed, freed or write-only handle
   * cannot be checked here and stays the caller's fault, as with `fread`
   * itself. Every read goes through `ReadTypedFile` in `TypedFileRead.h`
   * beside this file: one `fread` per request, classified there by its own
   * indicators, the error indicator before the end-of-input indicator.
   * @pre A null `file` is answered, never dereferenced and never read
   * through. No read is issued, and the first read this function needs is
   * a failed reading through `ReadTypedFile`: `ReaderFailed` with
   * `allocationFailed` false, an empty frame, `bytesReceived` exactly the
   * supplied `initialBytes` count with `claimedFrameBytes` set when those
   * bytes already completed the size prefix, and `nextOffset` as computed
   * below. Steps that need no read keep their order and come first: a span
   * longer than 8 bytes is refused in full, supplied bytes that cannot be
   * stored are `ReaderFailed` with `allocationFailed` true, and a complete
   * supplied prefix whose claim stands outside the section 7.4 bounds is
   * `InvalidSize`; on each of those the null handle is never consulted.
   *
   * At most one frame is read, and never a byte past its end, so the file
   * stands at the next frame when this returns `Complete`. Reading goes in
   * blocks of 64 KiB, as the legacy line reader's does. The frame's storage is
   * a local vector that grows only by inserting a block of bytes the file
   * actually gave (the first step inserting the supplied span, at most 8
   * bytes), at the vector's own growth on insert: it is never
   * sized or reserved from the claim, so a large claim alone takes no memory.
   * Only `Complete` moves that storage into the result; on every other
   * outcome the result's frame is empty and the local storage is destroyed.
   * Logically held bytes are the received bytes counted in `bytesReceived`
   * and, on `Complete`, held in `frame`: never more than this one frame.
   * Allocator capacity is separate: the local vector grows by its own insert
   * growth as blocks arrive and may exceed the logically held count, so no
   * capacity bound follows from the claim here. Reading this function proves
   * only that the claim allocates nothing and storage grows only with bytes
   * actually received; a standard library's growth factor and peak capacity
   * are measured facts for the proof role, not stated here.
   *
   * Each read's delivered count is added to `bytesReceived` -- and to the
   * size prefix when it completes it, decoding `claimedFrameBytes` --
   * before its outcome is classified, so bytes a failing read delivered
   * are counted too. By `ReadTypedFile`'s outcome:
   * - clean end of input (its `End`): the delivered bytes are kept and
   *   stored, then the position classifies -- `NoFrame` when not one byte
   *   of the frame was received, `CutFrame` when the input ended inside
   *   the size prefix, the record or the digest; bytes that instead
   *   complete the frame still make it `Complete`. A short clean read is
   *   followed by one more read, which the already-ended handle answers
   *   with 0 bytes and no `fread`, so the classification is reached and
   *   cannot spin. A clean end is not a failed reading and never yields
   *   `ReaderFailed` (contract 30ca2d section 8.3 row 2 against rows 6
   *   to 9).
   * - failed reading (its `ReadFailed`: the error indicator standing
   *   before a read or after a short one, a short read with neither
   *   indicator, or a null handle): `ReaderFailed` with
   *   `allocationFailed` false; the bytes that read delivered are counted
   *   and the claim decoded, but not stored, and the frame stays empty.
   * - the memory for bytes a `Complete` or clean-end read delivered ran
   *   out when they were stored: `ReaderFailed` with `allocationFailed`
   *   true. A failed reading is decided before any store of its bytes,
   *   so it is never reported as an allocation failure.
   * A whole request delivered is `Complete` in `ReadTypedFile` however the
   * indicators stand afterwards; a failure noticed only then is decided
   * by the next read, with those bytes already kept.
   *
   * All offset arithmetic is 64-bit. If `frameOffset` plus the bytes received
   * cannot be represented, the outcome is `ReaderFailed` and `nextOffset`
   * saturates as documented on the field, instead of wrapping silently.
   *
   * @param file the borrowed binary file, or null as documented above.
   * @param frameOffset the file offset at which this frame starts, in bytes.
   * @return the outcome with the exact count received and the next offset;
   *   on `Complete`, the frame's bytes, prefix and digest included.
   */
  [[nodiscard]] TypedFrameRead
  ReadTypedFrame(std::FILE* file, std::span<const std::uint8_t> initialBytes, std::uint64_t frameOffset);
} // namespace scfa::performance
