// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "core/CameraTimeline.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace scfa::performance
{
  CameraWindow CameraTimeline::Observe(
    const JsonNode* const trace,
    const std::uint64_t sequence
  )
  {
    if (mSequence != 0 && sequence - mSequence != 1) {
      mRevision = 0;
      mDistance.reset();
      mFocus.reset();
      mViewEpoch.reset();
    }
    mSequence = sequence;
    CameraWindow result{};
    if (trace == nullptr || trace->kind == Kind::Null) {
      return result;
    }
    const auto& record = Require(trace, Kind::Object, "camera trace needs an object");
    result.firstRevision = OptionalUnsigned(record.Get("firstRevision"), "firstRevision").value_or(0);
    result.lastRevision = OptionalUnsigned(record.Get("lastRevision"), "lastRevision").value_or(0);
    if (result.firstRevision > result.lastRevision) {
      throw std::runtime_error("camera revision window is reversed");
    }
    const bool lost = OptionalUnsigned(record.Get("capacityUnavailable"), "capacityUnavailable").value_or(0) != 0 ||
      OptionalUnsigned(record.Get("storageUnavailable"), "storageUnavailable").value_or(0) != 0;
    result.incomplete = lost || OptionalUnsigned(record.Get("invalidPose"), "invalidPose").value_or(0) != 0;

    auto nextRevision = result.firstRevision;
    decltype(mViewEpoch) windowViewEpoch;
    const auto include = [&] {
      if (mRevision < result.firstRevision || mRevision > result.lastRevision || !mDistance) {
        return;
      }
      result.incomplete |= mRevision != nextRevision;
      if (mRevision != result.lastRevision) {
        nextRevision = mRevision + 1;
      }
      if (mViewEpoch) {
        result.mixedView |= windowViewEpoch && windowViewEpoch != mViewEpoch;
        windowViewEpoch = mViewEpoch;
      }
      result.nearDistance = std::min(result.nearDistance.value_or(*mDistance), *mDistance);
      result.farDistance = std::max(result.farDistance.value_or(*mDistance), *mDistance);
      result.focusChanged |= result.lastFocus && mFocus && *result.lastFocus != *mFocus;
      result.lastFocus = mFocus;
    };
    include();
    for (const auto& entry : Require(record.Get("changes"), Kind::Array, "camera changes need an array").items) {
      const auto& change = Require(&entry, Kind::Object, "camera change needs an object");
      const auto revision = OptionalUnsigned(change.Get("revision"), "camera revision").value_or(0);
      if (revision <= mRevision) {
        throw std::runtime_error("camera revisions must increase");
      }
      if (revision - mRevision != 1) {
        mDistance.reset();
        mFocus.reset();
        mViewEpoch.reset();
      }
      mRevision = revision;
      const auto view = OptionalUnsigned(change.Get("view"), "camera view");
      const auto epoch = OptionalUnsigned(change.Get("replaySeekEpoch"), "camera seek epoch");
      if (view && epoch) {
        const auto identity = std::pair{*view, *epoch};
        if (mViewEpoch && *mViewEpoch != identity) {
          mDistance.reset();
          mFocus.reset();
        }
        mViewEpoch = identity;
      }
      if (const auto* delta = change.Get("distance")) {
        if (delta->kind != Kind::Number || !std::isfinite(delta->number) || delta->number <= 0.0) {
          throw std::runtime_error("camera distance needs a finite positive value");
        }
        mDistance = delta->number;
      }
      if (const auto* focus = change.Get("focus")) {
        const auto& coordinates = Require(focus, Kind::Array, "camera focus needs an array").items;
        if (coordinates.size() != 3) {
          throw std::runtime_error("camera focus needs three coordinates");
        }
        std::array<double, 3> position;
        for (std::size_t axis = 0; axis < position.size(); ++axis) {
          const auto& value = Require(&coordinates[axis], Kind::Number, "camera focus needs numeric coordinates");
          if (!std::isfinite(value.number)) {
            throw std::runtime_error("camera focus needs finite coordinates");
          }
          position[axis] = value.number;
        }
        mFocus = position;
      }
      include();
    }
    if (result.lastRevision != 0 && (mRevision != result.lastRevision || !result.farDistance)) {
      result.incomplete = true;
    }
    if (lost) {
      mDistance.reset();
      mFocus.reset();
      mViewEpoch.reset();
    }
    return result;
  }
} // namespace scfa::performance
