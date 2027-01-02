// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Inside the performance recorder only (cmake/ScfaPerformanceRecordingSchema.cmake).
#ifndef SCFA_PERFORMANCE_RECORDER_INSIDE
#error "An inner header of the performance recorder: use moho/telemetry/adapters/session/RecordingSession.h, or add there what you need."
#endif

#include <cstdint>
#include <optional>

namespace moho::perfpanel::recording
{
  /**
   * @brief What may happen next with one stored value and its cause field.
   *
   * - `PresentValue`: the value field stands in the record (a stored 0 stands too) and
   *   no populated cause stands beside it: the cause field is absent, or stands holding
   *   0, which is no cause. The value may be used.
   * - `AbsentWithCause`: no value stands, and the cause field holds a nonzero number: a
   *   cause this version declares, or one a newer version added. The record counts; the
   *   cause is not this decision's to name.
   * - `AbsentWithoutCause`: no value stands, and no cause is populated (the cause field
   *   is absent, or stands holding 0). The record counts, and the value counts as a
   *   value without a cause.
   * - `Contradictory`: the value stands, and the cause field beside it holds a nonzero
   *   number, declared or not. No owner can make that pair; the reader answers
   *   contradictory.
   */
  enum class ValueCauseAdmission
  {
    PresentValue,
    AbsentWithCause,
    AbsentWithoutCause,
    Contradictory,
  };

  /**
   * @brief The admission of one value/cause pair, decided from the pair alone.
   *
   * @param valuePresent whether the optional value field stands in the record. The
   * stored number itself is never looked at: a present 0 is a present value.
   * @param causeField the cause field as stored: disengaged when no cause field stands
   * in the record, engaged with its stored number (the schema's `Cause` word) when one
   * stands. The number 0 is no populated cause.
   * @return `PresentValue` for a present value with no populated cause beside it (the
   * cause field absent or holding 0), `Contradictory` for a present value whose cause
   * field holds any nonzero number, `AbsentWithCause` for an absent value whose cause
   * field holds any nonzero number, and `AbsentWithoutCause` for an absent value with
   * no populated cause, the field absent or holding 0.
   *
   * Tolerating a written 0 cause beside a present value is the reader's alone: a
   * writer still omits the cause field beside any present value.
   *
   * Only presence and zero against nonzero are looked at, so every value/cause pair of
   * every table takes this one decision, and a nonzero cause a newer version added is
   * admitted or refused exactly as a declared one is. No cause is named here, and no
   * field is admitted or refused by name.
   */
  [[nodiscard]] constexpr ValueCauseAdmission AdmissionOfValueCause(
    const bool valuePresent,
    const std::optional<std::uint16_t> causeField
  ) noexcept
  {
    if (valuePresent) {
      if (causeField.has_value() && *causeField != 0) {
        return ValueCauseAdmission::Contradictory;
      }
      return ValueCauseAdmission::PresentValue;
    }
    if (causeField.has_value() && *causeField != 0) {
      return ValueCauseAdmission::AbsentWithCause;
    }
    return ValueCauseAdmission::AbsentWithoutCause;
  }
} // namespace moho::perfpanel::recording
