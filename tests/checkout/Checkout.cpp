// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "Checkout.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <system_error>

#if SCFA_PLATFORM_WINDOWS
#include <windows.h>
#elif SCFA_PLATFORM_MACOS
#include <cstdint>
#include <mach-o/dyld.h>
#endif

namespace
{
  namespace fs = std::filesystem;

  /** The program that runs, or an empty path when the system does not tell. */
  fs::path ThisProgram()
  {
#if SCFA_PLATFORM_WINDOWS
    std::wstring path(32768, L'\0'); // the longest path of Windows
    path.resize(::GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size())));
    return path;
#elif SCFA_PLATFORM_MACOS
    std::uint32_t size = 0;
    ::_NSGetExecutablePath(nullptr, &size);
    std::string path(size, '\0');
    if (::_NSGetExecutablePath(path.data(), &size) != 0) {
      return {};
    }
    path.resize(path.find('\0'));
    return path;
#else
    std::error_code error;
    return fs::read_symlink("/proc/self/exe", error);
#endif
  }

  /**
   * The folder of the paths, in the build folder that holds this program: the nearest folder above it that a
   * configure made (it has a CMakeCache.txt), for this program's configuration; empty when no such folder is above
   * it. A folder above that build is another build's, and its records are not this test's.
   */
  fs::path FolderOfPaths()
  {
    std::error_code error;
    fs::path above = fs::weakly_canonical(ThisProgram(), error);
    while (above.has_relative_path()) {
      above = above.parent_path();
      if (fs::is_regular_file(above / "CMakeCache.txt", error)) {
        return above / "paths-for-tests" / SCFA_CONFIGURATION;
      }
    }
    return {};
  }
} // namespace

std::string scfa::tests::PathFromBuild(
  const std::string_view name
)
{
  static const fs::path folder = FolderOfPaths();
  std::ifstream file(folder / name, std::ios::binary);
  std::string path{std::istreambuf_iterator<char>(file), {}};
  if (folder.empty() || path.empty()) {
    throw std::runtime_error(
      "<no " + std::string(name) + " in paths-for-tests of the build folder that the test's program lies in>"
    );
  }
  return path;
}

std::string scfa::tests::InCheckout(
  const std::string_view path
)
{
  static const std::string checkout = PathFromBuild("checkout");
  std::string whole = checkout;
  if (!path.empty()) {
    whole.append("/").append(path);
  }
  return whole;
}
