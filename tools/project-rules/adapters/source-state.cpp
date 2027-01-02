// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Observes identity and both write and change times without opening source contents.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#if defined(_WIN32) && !defined(_WIN32_WINNT)
#define _WIN32_WINNT 0x0602 // FILE_ID_INFO is of Windows 8. Before every header, as the first one of mingw-w64 says Windows 7
#endif

#include "source-state.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstring>
#else
#include <cerrno>
#include <sys/stat.h>
#endif

namespace architecture_check
{
#ifndef _WIN32
  static SourceObservation ObserveNative(const char* path, bool contents);
#endif
  std::optional<SourceState> StateOfSource(
    const std::filesystem::path& file
  )
  {
#ifdef _WIN32
    SourceState state{};
    const HANDLE handle = CreateFileW(
      file.c_str(),
      FILE_READ_ATTRIBUTES,
      FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
      nullptr,
      OPEN_EXISTING,
      FILE_FLAG_OPEN_REPARSE_POINT,
      nullptr
    );
    if (handle == INVALID_HANDLE_VALUE) {
      return std::nullopt;
    }
    FILE_ID_INFO id{};
    FILE_BASIC_INFO times{};
    FILE_STANDARD_INFO size{};
    const bool valid = GetFileInformationByHandleEx(handle, FileIdInfo, &id, sizeof(id)) &&
      GetFileInformationByHandleEx(handle, FileBasicInfo, &times, sizeof(times)) &&
      GetFileInformationByHandleEx(handle, FileStandardInfo, &size, sizeof(size)) && !size.Directory &&
      (times.FileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) == 0 && times.ChangeTime.QuadPart != 0;
    CloseHandle(handle);
    if (!valid) {
      return std::nullopt;
    }
    state = {
      id.VolumeSerialNumber,
      0,
      0,
      static_cast<std::uint64_t>(size.EndOfFile.QuadPart),
      static_cast<std::uint64_t>(times.LastWriteTime.QuadPart),
      static_cast<std::uint64_t>(times.ChangeTime.QuadPart)
    };
    std::memcpy(state.data() + 1, id.FileId.Identifier, sizeof(id.FileId.Identifier));
    return state;
#else
    return ObserveSource(file, true).state;
#endif
  }

  SourceObservation ObserveSource(
    const std::filesystem::path& file,
    bool contents
  )
  {
#ifdef _WIN32
    const auto status = std::filesystem::symlink_status(file);
    return {
      std::filesystem::is_symlink(status) ? 'l'
        : std::filesystem::exists(status) ? 'p'
                                          : '-',
      contents ? StateOfSource(file) : std::nullopt
    };
#else
    return ObserveNative(file.c_str(), contents);
#endif
  }

#ifndef _WIN32
  static SourceObservation ObserveNative(
    const char* path,
    bool contents
  )
  {
    struct stat found{};
    if (lstat(path, &found) != 0) {
      return {errno == ENOENT || errno == ENOTDIR ? '-' : '?', {}};
    }
    if (S_ISLNK(found.st_mode)) {
      return {'l', {}};
    }
    if (!contents || !S_ISREG(found.st_mode)) {
      return {'p', {}};
    }
#ifdef __APPLE__
    const auto& written = found.st_mtimespec;
    const auto& changed = found.st_ctimespec;
#else
    const auto& written = found.st_mtim;
    const auto& changed = found.st_ctim;
#endif
    // Whole-second change stamps do not prove that two same-size writes are distinct.
    if (changed.tv_nsec == 0) {
      return {'p', {}};
    }
    return {
      'p',
      SourceState{
        static_cast<std::uint64_t>(found.st_dev),
        static_cast<std::uint64_t>(found.st_ino),
        0,
        static_cast<std::uint64_t>(found.st_size),
        static_cast<std::uint64_t>(written.tv_sec),
        static_cast<std::uint64_t>(written.tv_nsec),
        static_cast<std::uint64_t>(changed.tv_sec),
        static_cast<std::uint64_t>(changed.tv_nsec)
      }
    };
  }
#endif

  SourceObserver::SourceObserver(
    const std::filesystem::path& root
  )
    : path_(root.native())
  {
    if (!path_.empty() && path_.back() != std::filesystem::path::preferred_separator) {
      path_ += std::filesystem::path::preferred_separator;
    }
    prefix_ = path_.size();
  }

  SourceObservation SourceObserver::Read(
    std::string_view name,
    bool contents
  )
  {
    path_.resize(prefix_);
#ifdef _WIN32
    path_ += std::filesystem::path(std::u8string(name.begin(), name.end())).native();
    return ObserveSource(path_, contents);
#else
    path_ += name;
    return ObserveNative(path_.c_str(), contents);
#endif
  }
} // namespace architecture_check
