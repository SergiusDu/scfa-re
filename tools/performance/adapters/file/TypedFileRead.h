// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <span>

namespace scfa::performance
{
  /**
   * How one native file read ended. The terminal cases are told apart here,
   * at the `fread` that made them, because the result is all a later layer
   * has: a clean end of input and a failed reading must never reach it as
   * one answer (contract 30ca2d section 8.3 row 2: a failed reading is
   * `reader-failed`, which says nothing about the file; a clean end inside
   * a frame is an interrupted or cut recording). A `std::istream` over a
   * library file buffer cannot make that distinction reliably: a failing
   * `fread` inside the buffer is presented down the same end-of-input path,
   * and a buffer that reports its failure by throwing can leave `gcount()`
   * at 0 after bytes were delivered. This operation therefore reads the
   * `std::FILE` directly and classifies by its own indicators.
   */
  enum class TypedFileReadOutcome
  {
    /** The whole request was delivered: `bytesDelivered` equals the destination size. */
    Complete,
    /** The input ended before the request was filled; the bytes delivered stand in the destination prefix. */
    End,
    /** The reading failed, or the request itself was refused before any reading; see the function contract. */
    ReadFailed,
  };

  /**
   * The result of one native file read. Plain data: the destination span
   * itself holds the bytes, so this carries only how many of them a read
   * actually delivered.
   */
  struct TypedFileRead
  {
    TypedFileReadOutcome outcome = TypedFileReadOutcome::ReadFailed;
    /**
     * Bytes one `fread` actually delivered into the destination, the
     * prefix of the destination that holds them. Set from the `fread`
     * return count before the outcome is classified, so bytes a failing
     * read delivered are kept and counted, never discarded.
     */
    std::size_t bytesDelivered = 0;
  };

  /**
   * Null-safe owner for a borrowed-by-opening `std::FILE`: closing a failed
   * open (a null handle) is a no-op, so a caller can own the handle first and
   * report the failure itself instead of destroying the owner through
   * `std::fclose(nullptr)`. A non-null handle is closed exactly once.
   */
  struct CloseTypedFile
  {
    void
    operator()(
      std::FILE* const file
    ) const
    {
      if (file != nullptr) {
        static_cast<void>(std::fclose(file));
      }
    }
  };

  /**
   * Read at most one request of bytes from `file` into `destination`, with
   * exactly one `fread` of element size 1: the return count is then a byte
   * count, with no partial element to judge. Both `file` and `destination`
   * are borrowed: this operation allocates nothing, opens nothing and
   * closes nothing. The caller owns `file`, opened for binary reading by
   * the one opening owner, `platform::OpenFile` or `platform::OpenSharedFile`
   * in `src/platform/OpenFile.h`, and closes it. A file opened in text mode
   * is outside this contract: translation would make the delivered byte
   * count differ from the bytes on disk.
   *
   * There is no loop and no retry: one call makes progress, reaches the end
   * of the input, or fails, so a caller looping on `Complete` advances by
   * the bytes delivered each time and stops at the first other outcome. It
   * can neither spin on zero progress nor read a byte past the destination.
   *
   * Terminal cases, in the order they are decided:
   *
   * - `file` is null, or `destination` is empty: `ReadFailed` with 0 bytes
   *   delivered, and no `fread` is issued. An empty request gets no evidence
   *   from `fread`: it returns 0 and sets no indicator whether the file is
   *   healthy, at its end or failed, so answering `Complete` would let a
   *   caller loop forever on zero progress and answering `End` would
   *   fabricate a clean end the file never showed. The request itself is
   *   the fault; the file is untouched and nothing about it is claimed.
   * - The handle already stands terminal before the read, its error
   *   indicator set or otherwise its end-of-input indicator set:
   *   `ReadFailed` or `End`, with 0 bytes, and no `fread` is issued through
   *   it, the error indicator deciding first when both stand. A handle that
   *   an earlier call left at `End` or at a failed reading is not read
   *   through again; the reader stops there instead of resuming it.
   * - `fread` delivers the whole request: `Complete`, however the
   *   indicators stand afterwards; a failure noticed only after a full
   *   delivery is decided by the next call's pre-read check, with these
   *   bytes already kept.
   * - `fread` delivers fewer bytes than requested and the error indicator
   *   stands: `ReadFailed`, with the delivered count kept. The error
   *   indicator is checked before the end-of-input indicator, so a read
   *   that both delivered bytes and failed is a failed reading, never a
   *   clean end.
   * - `fread` delivers fewer bytes and only the end-of-input indicator
   *   stands: `End`, with the delivered count kept.
   * - `fread` delivers fewer bytes and neither indicator stands:
   *   `ReadFailed`, with the delivered count kept. A conforming `fread`
   *   returns short only at end of input or on error, so this case is not
   *   expected from a library; counted as a failed reading rather than a
   *   clean end, because an unexplained shortfall shows no clean end.
   *
   * @pre `file` is null or a `std::FILE` open for binary reading by the
   *   opening owner above, used by this one reader at a time. Reading a
   *   closed, freed or write-only handle cannot be checked here and stays
   *   the caller's fault, as with `fread` itself.
   * @param file the borrowed file to read one request from.
   * @param destination the borrowed buffer holding at most one request; its
   *   size is the request bound, and only its first `bytesDelivered` bytes
   *   are written.
   * @return the outcome with the exact count the one `fread` delivered.
   */
  [[nodiscard]] inline TypedFileRead ReadTypedFile(
    std::FILE* const file,
    const std::span<std::uint8_t> destination
  )
  {
    if (file == nullptr || destination.empty()) {
      return {TypedFileReadOutcome::ReadFailed, 0};
    }
    if (std::ferror(file) != 0) {
      return {TypedFileReadOutcome::ReadFailed, 0};
    }
    if (std::feof(file) != 0) {
      return {TypedFileReadOutcome::End, 0};
    }
    const std::size_t delivered = std::fread(destination.data(), 1, destination.size(), file);
    if (delivered == destination.size()) {
      return {TypedFileReadOutcome::Complete, delivered};
    }
    if (std::ferror(file) != 0) {
      return {TypedFileReadOutcome::ReadFailed, delivered};
    }
    if (std::feof(file) != 0) {
      return {TypedFileReadOutcome::End, delivered};
    }
    return {TypedFileReadOutcome::ReadFailed, delivered};
  }
} // namespace scfa::performance
