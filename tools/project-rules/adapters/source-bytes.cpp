// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads a whole source, and refuses one that changes meanwhile.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "source-bytes.h"

#include <cstdint>
#include <fstream>
#include <stdexcept>

namespace architecture_check
{
  std::string BytesOfSource(
    const std::filesystem::path& file,
    std::size_t limit
  )
  {
    std::ifstream in(file, std::ios::binary | std::ios::ate);
    const std::streamoff size = in.tellg();
    if (size < 0 || static_cast<std::uintmax_t>(size) > limit) {
      throw std::runtime_error("cannot read " + file.string());
    }
    std::string result(static_cast<std::size_t>(size), '\0');
    in.seekg(0);
    if (!in.read(result.data(), size) || in.peek() != std::char_traits<char>::eof()) {
      throw std::runtime_error(file.string() + " changed while it was read");
    }
    return result;
  }
} // namespace architecture_check
