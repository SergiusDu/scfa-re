// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// scfa-re-setup: what it shares with the program that FAF's client starts (FafWrap.h). In a file that calls nothing of
// setup: a linker takes a library's object whole, so one call into Run.cpp would bring all of setup with it.

#include <ctime>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>

#include "Setup.h"
#include "platform/PlatformDefines.h"

namespace scfa::setup
{
  std::string ReadFile(
    const std::filesystem::path& path
  )
  {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
  }

  bool FileExists(
    const std::filesystem::path& path
  )
  {
    std::error_code error;
    return std::filesystem::is_regular_file(path, error);
  }

  std::string UtcNow()
  {
    const std::time_t now = std::time(nullptr);
    std::tm utc{};
#if SCFA_PLATFORM_WINDOWS
    gmtime_s(&utc, &now);
#else
    gmtime_r(&now, &utc);
#endif
    char text[32];
    std::strftime(text, sizeof text, "%Y-%m-%dT%H:%M:%SZ", &utc);
    return text;
  }
} // namespace scfa::setup
