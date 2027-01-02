// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "adapters/file/TypedFrameInput.h"

#include "adapters/file/TypedFileRead.h"
#include "moho/telemetry/format/layout/PerformanceRecordingFrameExtentAndDigest.h"

#include <algorithm>
#include <array>
#include <limits>
#include <new>
#include <stdexcept>
#include <utility>

namespace scfa::performance
{
  namespace
  {
    using moho::perfpanel::recording::ClaimedRecordBytesOf;
    using moho::perfpanel::recording::kDigestBytes;
    using moho::perfpanel::recording::kLargestClaimedRecordBytes;
    using moho::perfpanel::recording::kSizePrefixBytes;
    using moho::perfpanel::recording::kSmallestClaimedRecordBytes;

    constexpr std::size_t kReadBlockBytes = 64U * 1024U;
  } // namespace

  TypedFrameRead ReadTypedFrame(
    std::FILE* file,
    const std::span<const std::uint8_t> initialBytes,
    const std::uint64_t frameOffset
  )
  {
    std::vector<std::uint8_t> bytes;
    std::uint64_t received = 0;
    std::optional<std::uint64_t> claimedFrameBytes;
    bool allocationFailed = false;
    std::array<std::uint8_t, kSizePrefixBytes> prefix{};
    std::size_t prefixCount = 0;

    const auto decodeClaimOnce = [&] {
      if (!claimedFrameBytes.has_value() && prefixCount == kSizePrefixBytes) {
        claimedFrameBytes = ClaimedRecordBytesOf(prefix) + kSizePrefixBytes + kDigestBytes;
      }
    };

    const auto finish = [&](const TypedFrameOutcome outcome) {
      TypedFrameRead result;
      result.bytesReceived = received;
      result.claimedFrameBytes = claimedFrameBytes;
      result.allocationFailed = allocationFailed;
      if (received > std::numeric_limits<std::uint64_t>::max() - frameOffset) {
        result.outcome = TypedFrameOutcome::ReaderFailed;
        result.nextOffset = std::numeric_limits<std::uint64_t>::max();
        return result;
      }
      result.nextOffset = frameOffset + received;
      result.outcome = outcome;
      if (outcome == TypedFrameOutcome::Complete) {
        result.frame = std::move(bytes);
      }
      return result;
    };

    const auto append = [&](const std::span<const std::uint8_t> data) {
      try {
        bytes.insert(bytes.end(), data.begin(), data.end());
      } catch (const std::bad_alloc&) {
        allocationFailed = true;
        return false;
      } catch (const std::length_error&) {
        allocationFailed = true;
        return false;
      }
      return true;
    };

    // Both call sites pass want >= 1: a loop runs only while bytes are missing.
    const auto readChunk = [&](const std::size_t want, std::size_t& got) {
      got = 0;
      std::array<std::uint8_t, kReadBlockBytes> block;
      const TypedFileRead fileRead = ReadTypedFile(file, std::span<std::uint8_t>(block.data(), want));
      got = fileRead.bytesDelivered;
      const std::uint64_t before = received;
      received += got;
      if (before < kSizePrefixBytes && got > 0) {
        const auto take = std::min<std::size_t>(got, kSizePrefixBytes - static_cast<std::size_t>(before));
        std::copy_n(block.data(), take, prefix.begin() + static_cast<std::size_t>(before));
        prefixCount = static_cast<std::size_t>(before) + take;
        decodeClaimOnce();
      }
      if (fileRead.outcome == TypedFileReadOutcome::ReadFailed) {
        return false;
      }
      if (got == 0) {
        return true;
      }
      return append(std::span<const std::uint8_t>(block.data(), got));
    };

    received = static_cast<std::uint64_t>(initialBytes.size());
    prefixCount = std::min(initialBytes.size(), kSizePrefixBytes);
    std::copy_n(initialBytes.begin(), prefixCount, prefix.begin());
    decodeClaimOnce();
    if (initialBytes.size() > kLargestInitialTypedFrameBytes) {
      return finish(TypedFrameOutcome::ReaderFailed);
    }
    if (!initialBytes.empty() && !append(initialBytes)) {
      return finish(TypedFrameOutcome::ReaderFailed);
    }

    std::size_t got = 0;
    while (received < kSizePrefixBytes) {
      if (!readChunk(static_cast<std::size_t>(kSizePrefixBytes - received), got)) {
        return finish(TypedFrameOutcome::ReaderFailed);
      }
      if (got == 0) {
        return finish(received == 0 ? TypedFrameOutcome::NoFrame : TypedFrameOutcome::CutFrame);
      }
    }

    const std::uint64_t needed = *claimedFrameBytes;
    const std::uint64_t claim = needed - kSizePrefixBytes - kDigestBytes;
    if (claim < kSmallestClaimedRecordBytes || claim > kLargestClaimedRecordBytes) {
      return finish(TypedFrameOutcome::InvalidSize);
    }

    while (received < needed) {
      const auto want64 = std::min<std::uint64_t>(needed - received, kReadBlockBytes);
      if (!readChunk(static_cast<std::size_t>(want64), got)) {
        return finish(TypedFrameOutcome::ReaderFailed);
      }
      if (got == 0) {
        return finish(TypedFrameOutcome::CutFrame);
      }
    }

    return finish(TypedFrameOutcome::Complete);
  }
} // namespace scfa::performance
