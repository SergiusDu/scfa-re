// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The bytes of a source as they lie on the disk.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include <filesystem>
#include <string>

namespace architecture_check
{
  /** Throws when the file cannot be read, changes meanwhile or has more bytes than `limit`. */
  std::string BytesOfSource(const std::filesystem::path& file, std::size_t limit = std::string{}.max_size());
} // namespace architecture_check
