// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Takes content digests using the shared SHA-256 implementation.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "hash.h"

#include "scfa/core/algorithms/SHA256.h"

namespace architecture_check
{
  ContentDigest Digest(
    std::span<const std::string_view> chunks
  )
  {
    scfa::SHA256 hash;
    for (const auto bytes : chunks) {
      hash.Update(bytes.data(), bytes.size());
    }
    return hash.Snapshot();
  }

  ContentDigest Digest(
    std::string_view bytes
  )
  {
    return Digest(std::span(&bytes, 1));
  }
} // namespace architecture_check
