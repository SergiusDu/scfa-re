// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Reads the files in which Ninja and CMake say how the simulation was compiled, and names each path in one way.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
#include "compiler-evidence.h"

#include <algorithm>
#include <fstream>
#include <random>
#include <stdexcept>
#include <system_error>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace scfa::simulation_includes
{
  fs::path FromUtf8(
    const std::string_view text
  )
  {
    if (text.empty() || text.find('\0') != std::string_view::npos) {
      throw std::runtime_error("expected a nonempty path without NUL");
    }
    return fs::path{std::u8string(text.begin(), text.end())};
  }

  std::string ToUtf8(
    const fs::path& path
  )
  {
    const auto text = path.u8string();
    return std::string(text.begin(), text.end());
  }

  fs::path Resolve(
    const fs::path& directory,
    const std::string_view text
  )
  {
    return fs::weakly_canonical(directory / FromUtf8(text));
  }

  fs::path PathKey(
    const fs::path& path
  )
  {
    auto normal = path.lexically_normal();
#if defined(_WIN32)
    if (normal.empty()) {
      return normal;
    }
    const auto& text = normal.native();
    const auto length = static_cast<int>(text.size());
    const int bytes =
      LCMapStringEx(LOCALE_NAME_INVARIANT, LCMAP_LOWERCASE, text.data(), length, nullptr, 0, nullptr, nullptr, 0);
    if (bytes <= 0) {
      throw std::runtime_error("cannot normalize the letters of a Windows path");
    }
    std::wstring folded(bytes, L'\0');
    if (
      LCMapStringEx(
        LOCALE_NAME_INVARIANT, LCMAP_LOWERCASE, text.data(), length, folded.data(), bytes, nullptr, nullptr, 0
      ) != bytes
    ) {
      throw std::runtime_error("cannot normalize the letters of a Windows path");
    }
    return fs::path(std::move(folded)).make_preferred();
#else
    return normal;
#endif
  }

  bool HasPrefix(
    const fs::path& parent,
    const fs::path& path
  )
  {
    return std::ranges::mismatch(parent, path).in1 == parent.end();
  }

  bool IsBelow(
    const fs::path& parent,
    const fs::path& path
  )
  {
    const auto root = PathKey(parent);
    const auto candidate = PathKey(path);
    const auto [rootEnd, candidateEnd] = std::ranges::mismatch(root, candidate);
    return rootEnd == root.end() && candidateEnd != candidate.end();
  }

  std::string ReadFile(
    const fs::path& path
  )
  {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    const auto size = input.tellg();
    if (size < 0) {
      throw std::runtime_error("cannot read " + ToUtf8(path));
    }
    std::string text(static_cast<std::size_t>(size), '\0');
    input.seekg(0);
    if (!input.read(text.data(), static_cast<std::streamsize>(text.size()))) {
      throw std::runtime_error("incomplete read of " + ToUtf8(path));
    }
    return text;
  }

  std::vector<std::string> Lines(
    std::string_view text
  )
  {
    std::vector<std::string> result;
    while (!text.empty()) {
      const auto end = text.find('\n');
      auto line = text.substr(0, end);
      if (line.ends_with('\r')) {
        line.remove_suffix(1);
      }
      result.emplace_back(line);
      text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
    }
    return result;
  }

  std::string LowerAscii(
    std::string text
  )
  {
    for (char& letter : text) {
      if (letter >= 'A' && letter <= 'Z') {
        letter += 'a' - 'A';
      }
    }
    return text;
  }

  void WriteWhole(
    const fs::path& output,
    const std::string& text
  )
  {
    if (fs::is_regular_file(output) && fs::file_size(output) == text.size() && ReadFile(output) == text) {
      return;
    }
    fs::create_directories(output.parent_path());
    std::random_device random;
    fs::path staging;
    for (int attempt = 0; attempt < 8 && staging.empty(); ++attempt) {
      auto candidate = output;
      candidate += ".temporary-" + std::to_string(random());
      if (fs::create_directory(candidate)) {
        staging = std::move(candidate);
      }
    }
    if (staging.empty()) {
      throw std::runtime_error("cannot reserve a staging directory for " + ToUtf8(output));
    }
    const auto file = staging / "whole";
    try {
      std::ofstream stream(file, std::ios::binary);
      stream.exceptions(std::ios::failbit | std::ios::badbit);
      stream << text;
      stream.close();
      fs::rename(file, output);
    } catch (...) {
      std::error_code ignored;
      fs::remove(file, ignored);
      fs::remove(staging, ignored);
      throw;
    }
    fs::remove(staging);
  }
} // namespace scfa::simulation_includes
