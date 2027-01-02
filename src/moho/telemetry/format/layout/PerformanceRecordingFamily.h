// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Inside the performance recorder only (cmake/ScfaPerformanceRecordingSchema.cmake).
#ifndef SCFA_PERFORMANCE_RECORDER_INSIDE
#error "An inner header of the performance recorder: use moho/telemetry/adapters/session/RecordingSession.h, or add there what you need."
#endif

#include <cstddef>
#include <cstdint>
#include <span>

namespace moho::perfpanel::recording
{
  /**
   * How many bytes at the start of a recording file decide its family (reader) and
   * how many the finished header frame must hold for that decision (writer).
   * Bytes 0-3 are the record size, bytes 4-7 the root offset of the FlatBuffer record.
   */
  inline constexpr std::size_t kFamilyPrefixBytes = 8;

  /**
   * @brief The family of a performance recording, decided once from its first bytes.
   *
   * - `Typed`: the size-prefixed FlatBuffer records of `PerformanceRecording.fbs`.
   * - `Legacy`: the JSON lines the earlier writer wrote, read by the old reader alone.
   */
  enum class Family
  {
    Legacy,
    Typed,
  };

  /**
   * @brief The family of the recording whose first bytes are `firstBytes`.
   *
   * @param firstBytes the start of the file; only the first `kFamilyPrefixBytes` are looked
   * at, and a shorter input is looked at whole. Nothing is read past its end.
   * @return `Typed` when a zero byte stands among the bytes looked at, else `Legacy`.
   *
   * An empty input finds no zero byte and answers `Legacy`. Answers for files of 0 to 7
   * bytes -- no session header, a cut tail -- belong to the reader, which asks this
   * function only for the family. The file identifier is not compared here; the reader
   * compares it after the family is decided.
   */
  [[nodiscard]] constexpr Family FamilyOf(
    const std::span<const std::uint8_t> firstBytes
  ) noexcept
  {
    const std::size_t lookedAt = firstBytes.size() < kFamilyPrefixBytes ? firstBytes.size() : kFamilyPrefixBytes;
    for (std::size_t byte = 0; byte < lookedAt; ++byte) {
      if (firstBytes[byte] == 0) {
        return Family::Typed;
      }
    }
    return Family::Legacy;
  }

  /**
   * @brief Whether a writer may start a recording with this finished header frame.
   *
   * @param finishedHeaderFrame the header frame as it will stand at the start of the file:
   * the 4-byte record size, then the FlatBuffer record. Bytes 6 and 7 are the high bytes
   * of its root offset (at file offset 4, little-endian), so both zero means the offset is
   * below 65536, which holds only when nothing was written between the root table and
   * `Finish`.
   * @return true only when at least `kFamilyPrefixBytes` bytes are given and bytes 6 and 7
   * are both zero; a shorter frame is refused without reading past its end.
   *
   * The two zero bytes are the guarantee the reader's family decision stands on: damage
   * to any single byte of the first 8 leaves the other one zero, so one damaged initial
   * byte cannot take the recording out of its family. A writer that gets false here
   * refuses the start and creates no file.
   */
  [[nodiscard]] constexpr bool FinishedHeaderFrameIsAdmissible(
    const std::span<const std::uint8_t> finishedHeaderFrame
  ) noexcept
  {
    return finishedHeaderFrame.size() >= kFamilyPrefixBytes && finishedHeaderFrame[6] == 0 &&
      finishedHeaderFrame[7] == 0;
  }
} // namespace moho::perfpanel::recording
