// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads the files in which Ninja and CMake say how the simulation was compiled, and names each path in one way.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace scfa::simulation_includes
{
  namespace fs = std::filesystem;

  fs::path FromUtf8(std::string_view text);
  std::string ToUtf8(const fs::path& path);
  fs::path Resolve(const fs::path& directory, std::string_view text);

  /** A key by which two spellings of one path are equal: Windows ignores the case of letters. */
  fs::path PathKey(const fs::path& path);
  /** Whether <path> is <parent> or lies in it. Both are keys. */
  bool HasPrefix(const fs::path& parent, const fs::path& path);
  bool IsBelow(const fs::path& parent, const fs::path& path);

  std::string ReadFile(const fs::path& path);
  std::vector<std::string> Lines(std::string_view text);
  std::string LowerAscii(std::string text);

  /** Whoever reads <output> finds the old text or the whole new one. An equal text is not written again. */
  void WriteWhole(const fs::path& output, const std::string& text);
} // namespace scfa::simulation_includes
