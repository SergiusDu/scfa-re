// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// A content digest for the generation store.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

namespace architecture_check
{
  using ContentDigest = std::array<std::uint8_t, 32>;

  ContentDigest Digest(std::string_view bytes);
  ContentDigest Digest(std::span<const std::string_view> chunks);
} // namespace architecture_check
